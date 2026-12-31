#!/usr/bin/env python3
"""Send keyboard commands to the ESP32 over its USB serial connection."""
import argparse
import serial

parser = argparse.ArgumentParser()
parser.add_argument("--port", default="/dev/ttyACM0")
parser.add_argument(
    "command",
    nargs=argparse.REMAINDER,
    help="command, e.g. type hello or tap ENTER",
)
args = parser.parse_args()

with serial.Serial(args.port, 115200, timeout=5.0) as device:
    if args.command:
        cmd_line = " ".join(args.command)
        device.reset_input_buffer()
        device.write((cmd_line + "\n").encode())
        if cmd_line.strip():
            print(device.readline().decode(errors="replace").rstrip())
    else:
        print(
            "Connected. Commands: type TEXT, tap KEY, press KEY, release KEY, "
            "release-all, status, mouse, forget, reset, help"
        )
        try:
            while True:
                line = input("> ")
                if not line.strip():
                    continue
                device.write((line + "\n").encode())
                reply = device.readline().decode(errors="replace").rstrip()
                if reply:
                    print(reply)
        except (EOFError, KeyboardInterrupt):
            device.write(b"release-all\n")
            device.flush()
