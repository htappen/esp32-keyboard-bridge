# ESP32 Keyboard Bridge

ESP32-WROOM firmware that presents itself to one Android device as a standard
BLE HID keyboard. A browser connects to the ESP32-hosted page and sends real
key-down/key-up events over WebSocket. The page includes a text field and a US
QWERTY virtual keyboard.

## Build and flash

This follows the toolchain used by `../joycon`: ESP-IDF v5.3.1 and a classic
ESP32 target.

```sh
make -C firmware/test test
. /home/htappen/esp/esp-idf/export.sh
cd firmware
idf.py set-target esp32
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```

Or use `scripts/build-flash-monitor.sh /dev/ttyACM0`.

On first boot, the firmware tries saved station Wi-Fi credentials. If it
cannot connect, it creates `ESP32-Keyboard` with password `keyboard`; open
`http://192.168.4.1/`. On a normal network the page is also available at
`http://esp32-keyboard.local/` when mDNS is supported.

The configuration panel saves station credentials and can forget the bonded
Android host. Wi-Fi changes take effect after reboot. The first version has no
web authentication: any client able to reach the page can send keys.

## Serial CLI

The same keyboard output can be driven from the USB serial port:

```sh
python3 scripts/keyboard-serial.py --port /dev/ttyACM0 type 'hello world'
python3 scripts/keyboard-serial.py --port /dev/ttyACM0 tap ENTER
python3 scripts/keyboard-serial.py --port /dev/ttyACM0
```

Interactive commands are `type TEXT`, `tap KEY`, `press KEY`, `release KEY`,
and `release-all`. Supported names include `CTRL`, `ALT`, `SHIFT`, `ENTER`,
`TAB`, arrows, navigation keys, and function keys. The script requires
`pyserial`; the ESP-IDF Python environment already used for flashing normally
provides it.

## Current validation status

The portable keyboard core tests pass and the ESP-IDF image builds for ESP32.
BLE pairing/reconnect and end-to-end Android behavior require a physical board
and remain hardware validation items.
