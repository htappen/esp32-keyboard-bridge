#!/usr/bin/env python3
"""Send keyboard commands to the ESP32 over its USB serial connection."""
import argparse
import serial

parser = argparse.ArgumentParser()
parser.add_argument("--port", default="/dev/ttyACM0")
parser.add_argument("command", nargs="*", help="command, e.g. type hello or tap ENTER")
args = parser.parse_args()

with serial.Serial(args.port, 115200, timeout=0.2) as device:
    if args.command:
        device.write((" ".join(args.command) + "\n").encode())
        print(device.readline().decode(errors="replace").rstrip())
    else:
        print("Connected. Commands: type TEXT, tap KEY, press KEY, release KEY, release-all")
        try:
            while True:
                device.write((input("> ") + "\n").encode())
                reply = device.readline().decode(errors="replace").rstrip()
                if reply: print(reply)
        except (EOFError, KeyboardInterrupt):
            device.write(b"release-all\n")

