#!/usr/bin/env bash
set -euo pipefail
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IDF_ROOT="${IDF_PATH:-/home/htappen/esp/esp-idf}"
PORT="${1:-/dev/ttyACM0}"
source "$IDF_ROOT/export.sh" >/dev/null
cd "$PROJECT_DIR/firmware"
idf.py set-target esp32 build
idf.py -p "$PORT" flash monitor

