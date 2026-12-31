#include <Arduino.h>
#include <esp_ota_ops.h>

#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "ble_hid.h"
#include "config.h"
#include "config_store.h"
#include "hardware_ui.h"
#include "hid_state.h"
#include "led_priority.h"
#include "serial_cli.h"
#include "web_server.h"
#include "wifi_manager.h"

extern "C" bool verifyRollbackLater() {
    return true;
}

namespace {

ConfigStore configStore;
WifiManager wifiManager;
BleHidService bleHid;
HardwareUI hardwareUi;
WebServerApp webServer(configStore, wifiManager, bleHid, hardwareUi);

uint32_t bootMs = 0;
bool otaStabilityMarked = false;
bool rebootScheduled = false;
uint32_t rebootScheduledMs = 0;

hidcore::SerialCliParser serialCli;
char serialBuf[192] = {};
size_t serialLen = 0;
bool serialOverflow = false;
std::vector<hidcore::HidEvent> pendingSerialEvents;
size_t pendingSerialIndex = 0;
uint32_t lastSerialEmitMs = 0;
uint8_t serialEmitRetries = 0;
std::string pendingSerialReply;

const char* wifiModeName(hidcore::WifiMode mode) {
    switch (mode) {
        case hidcore::WifiMode::ApActive:
            return "ap";
        case hidcore::WifiMode::StaConnected:
            return "sta";
        case hidcore::WifiMode::StaConnecting:
            return "connecting";
        case hidcore::WifiMode::StaReconnecting:
            return "reconnecting";
        case hidcore::WifiMode::Boot:
        default:
            return "boot";
    }
}

void scheduleReboot(uint32_t nowMs) {
    if (!rebootScheduled) {
        rebootScheduled = true;
        rebootScheduledMs = nowMs;
    }
}

void clearPendingSerialEvents() {
    pendingSerialEvents.clear();
    pendingSerialIndex = 0;
    serialEmitRetries = 0;
    pendingSerialReply.clear();
}

void performFactoryReset(uint32_t nowMs) {
    Serial.println("[sys] Factory reset: releasing HID, wiping BLE bonds and NVS...");
    serialCli.reset();
    clearPendingSerialEvents();
    bleHid.releaseAll();
    bleHid.forgetBond();
    configStore.clear();
    scheduleReboot(nowMs);
}

void processPendingSerialEvents(uint32_t nowMs) {
    if (pendingSerialIndex >= pendingSerialEvents.size()) {
        return;
    }

    const bool firstImmediate = (pendingSerialIndex == 0 && serialEmitRetries == 0);
    if (!firstImmediate && static_cast<uint32_t>(nowMs - lastSerialEmitMs) < 8) {
        return;
    }

    if (bleHid.enqueueEvent(pendingSerialEvents[pendingSerialIndex])) {
        ++pendingSerialIndex;
        serialEmitRetries = 0;
        lastSerialEmitMs = nowMs;
        bleHid.processQueue();

        if (pendingSerialIndex >= pendingSerialEvents.size()) {
            if (!pendingSerialReply.empty()) {
                Serial.println(pendingSerialReply.c_str());
            }
            clearPendingSerialEvents();
        }
        return;
    }

    lastSerialEmitMs = nowMs;
    ++serialEmitRetries;
    if (serialEmitRetries >= 25) {
        Serial.println("ERR queue full");
        clearPendingSerialEvents();
    }
}

void handleSerialCommand(const char* line) {
    const hidcore::SerialParseResult res = serialCli.parse(line);
    switch (res.kind) {
        case hidcore::SerialCommandKind::Empty:
            break;

        case hidcore::SerialCommandKind::HidEvents:
            if (res.events.empty()) {
                if (!res.reply.empty()) {
                    Serial.println(res.reply.c_str());
                }
            } else {
                pendingSerialEvents = res.events;
                pendingSerialIndex = 0;
                serialEmitRetries = 0;
                pendingSerialReply = res.reply;
                processPendingSerialEvents(millis());
            }
            break;

        case hidcore::SerialCommandKind::Status: {
            const WifiStatus w = wifiManager.getStatus();
            const BleStatus b = bleHid.getStatus();
            Serial.printf(
                "[status] fw=%s wifi=%s ssid=%s ip=%s mdns=%s ble=%s name=%s bonded=%d addr=%s heap=%lu up=%lus\n",
                FW_VERSION,
                wifiModeName(w.mode),
                w.ssid.c_str(),
                w.ip.c_str(),
                w.mdns.c_str(),
                b.connected ? "connected" : "advertising",
                b.deviceName.c_str(),
                b.bonded ? 1 : 0,
                b.bondedAddr.c_str(),
                static_cast<unsigned long>(ESP.getFreeHeap()),
                static_cast<unsigned long>(millis() / 1000));
            break;
        }

        case hidcore::SerialCommandKind::MouseTest: {
            hidcore::HidEvent move{hidcore::HidEventType::MouseMove, 0, 0, 0, 20, 0, 0, 0};
            if (bleHid.enqueueEvent(move)) {
                Serial.println("[cmd] Sent test mouse move (+20, 0)");
            } else {
                Serial.println("ERR queue full");
            }
            break;
        }

        case hidcore::SerialCommandKind::ForgetBond:
            serialCli.reset();
            clearPendingSerialEvents();
            bleHid.forgetBond();
            Serial.println("[cmd] BLE bond forgotten");
            break;

        case hidcore::SerialCommandKind::FactoryReset:
            performFactoryReset(millis());
            break;

        case hidcore::SerialCommandKind::Help:
        case hidcore::SerialCommandKind::Error:
        default:
            if (!res.reply.empty()) {
                Serial.println(res.reply.c_str());
            }
            break;
    }
}

void pollSerialCommands() {
    if (pendingSerialIndex < pendingSerialEvents.size()) {
        return;
    }
    if (!Serial.available()) {
        return;
    }
    while (pendingSerialIndex >= pendingSerialEvents.size() && Serial.available() > 0) {
        const int c = Serial.read();
        if (c < 0) {
            break;
        }
        if (c == '\n' || c == '\r') {
            if (serialOverflow) {
                Serial.println("ERR line too long");
                serialLen = 0;
                serialOverflow = false;
            } else if (serialLen > 0) {
                serialBuf[serialLen] = '\0';
                handleSerialCommand(serialBuf);
                serialLen = 0;
            }
        } else if (serialOverflow) {
            continue;
        } else if (serialLen + 1 < sizeof(serialBuf)) {
            serialBuf[serialLen++] = static_cast<char>(c);
        } else {
            serialOverflow = true;
        }
    }
}

}  // namespace

void setup() {
    Serial.begin(115200);
    Serial.setTxTimeoutMs(0);

    bootMs = millis();

    const esp_partition_t* running = esp_ota_get_running_partition();
    esp_ota_img_states_t otaState = ESP_OTA_IMG_UNDEFINED;
    if (running != nullptr && esp_ota_get_state_partition(running, &otaState) == ESP_OK) {
        Serial.printf("[boot] fw=%s part=%s ota_state=%d\n",
                      FW_VERSION, running->label, static_cast<int>(otaState));
    } else {
        Serial.printf("[boot] fw=%s ota_state=unknown\n", FW_VERSION);
    }

    hardwareUi.begin();
    configStore.begin();
    bleHid.begin(configStore.getBleName());
    wifiManager.begin(configStore.getSsid(), configStore.getPassword());
    webServer.begin();

    Serial.println("[boot] Services initialized");
}

void loop() {
    const uint32_t now = millis();

    wifiManager.loop(now);
    bleHid.processQueue();
    webServer.loop(now);

    WebServerApp::PendingCmd cmd = WebServerApp::PendingCmd::None;
    while ((cmd = webServer.consumePendingCmd()) != WebServerApp::PendingCmd::None) {
        switch (cmd) {
            case WebServerApp::PendingCmd::BleAdvertise:
                serialCli.reset();
                clearPendingSerialEvents();
                bleHid.restartAdvertising();
                break;
            case WebServerApp::PendingCmd::BleForget:
                serialCli.reset();
                clearPendingSerialEvents();
                bleHid.forgetBond();
                break;
            case WebServerApp::PendingCmd::Reboot:
                serialCli.reset();
                clearPendingSerialEvents();
                bleHid.releaseAll();
                scheduleReboot(now);
                break;
            case WebServerApp::PendingCmd::FactoryReset:
                performFactoryReset(now);
                break;
            case WebServerApp::PendingCmd::None:
            default:
                break;
        }
    }

    const WifiStatus wifiSt = wifiManager.getStatus();
    const BleStatus bleSt = bleHid.getStatus();
    hidcore::LedInputs ledInputs{};
    ledInputs.otaInProgress = webServer.isOtaInProgress();
    ledInputs.staConnecting = (wifiSt.mode == hidcore::WifiMode::Boot ||
                               wifiSt.mode == hidcore::WifiMode::StaConnecting ||
                               wifiSt.mode == hidcore::WifiMode::StaReconnecting);
    ledInputs.staConnected = (wifiSt.mode == hidcore::WifiMode::StaConnected);
    ledInputs.bleConnected = bleSt.connected;

    const hidcore::ButtonAction btn = hardwareUi.loop(now, ledInputs);
    if (btn == hidcore::ButtonAction::ReAdvertise) {
        serialCli.reset();
        clearPendingSerialEvents();
        bleHid.restartAdvertising();
    } else if (btn == hidcore::ButtonAction::FactoryReset) {
        performFactoryReset(now);
    }

    if (!otaStabilityMarked && static_cast<uint32_t>(now - bootMs) >= OTA_STABILITY_MS) {
        otaStabilityMarked = true;
        const esp_err_t err = esp_ota_mark_app_valid_cancel_rollback();
        Serial.printf("[ota] Marked running app valid (err=%d)\n", static_cast<int>(err));
    }

    processPendingSerialEvents(now);
    pollSerialCommands();

    if (rebootScheduled && static_cast<uint32_t>(now - rebootScheduledMs) >= 500) {
        Serial.println("[sys] Restarting...");
        ESP.restart();
    }
}
