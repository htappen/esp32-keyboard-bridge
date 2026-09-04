# ESP32 Keyboard Bridge — Implementation Plan

## Goal

An ESP32-WROOM board will act as a BLE HID keyboard for one Android device.
Another device connects to a web page hosted by the ESP32 and sends keyboard
events to it. The web interface will include both a text entry area and a full
US QWERTY on-screen keyboard.

## Confirmed behavior

- Try saved Wi-Fi station settings at startup.
- If station mode fails, start a SoftAP and serve the page there.
- Publish an mDNS hostname when connected to an existing network.
- Use standard BLE HID keyboard reports.
- Support one paired Android host at a time.
- Provide a configuration menu to forget the paired host and configure Wi-Fi.
- Leave the web interface unauthenticated for the first version.
- Use a US QWERTY layout.
- Treat browser input as real key presses and releases, including modifiers and
  special keys.

## Architecture

The firmware will be an ESP-IDF project targeting the classic ESP32/WROOM-32,
following the build and flash conventions in `../joycon`:

```text
browser -> HTTP/WebSocket -> keyboard state -> BLE HID keyboard -> Android
                         \-> configuration/NVS/Wi-Fi management
```

Platform-independent keyboard state and HID report conversion will be tested
on the host. Bluetooth, Wi-Fi, HTTP, WebSocket, and NVS code will be isolated in
ESP-IDF components. The Bluetooth implementation will use the stack best suited
to standard BLE HID on this target, with stack-specific code kept behind a small
keyboard-output API.

## Delivery phases

1. Project foundation: ESP-IDF project, 4 MB partitions, embedded web assets,
   build/flash workflow, and serial logging.
2. Keyboard core: HID usage codes, key-down/up tracking, modifiers,
   simultaneous keys, report generation, and release-all safety handling.
3. BLE HID: standard keyboard GATT/HID services, advertising, pairing,
   reconnect, one-host policy, and forget-host support.
4. Networking/web server: station-first startup, SoftAP fallback, mDNS,
   embedded SPA, and WebSocket event transport.
5. Browser UI: text entry, full virtual QWERTY keyboard, special keys, status,
   focus-loss handling, and release/reset controls.
6. Configuration/persistence: Wi-Fi settings, mDNS name, host status, reboot,
   factory reset, and NVS storage.
7. Tests: host tests for reports, modifiers, rollover, mappings, malformed
   messages, and stuck-key recovery.
8. Hardware validation: Android pairing, reconnect, all key classes, mDNS,
   SoftAP fallback, Wi-Fi reconfiguration, forgetting, and reset behavior.

## Safety and scope notes

All browser clients with network access can control the paired Android device in
this version. The design leaves room for adding authentication later. Keys are
released when the WebSocket closes, the browser loses focus, the reset control
is used, or an inactivity timeout expires.

