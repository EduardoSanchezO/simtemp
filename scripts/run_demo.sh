#!/bin/bash

set -e
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
MOD="$ROOT_DIR/kernel/nxp_simtemp.ko"
CLI="$ROOT_DIR/user/cli/main.py"

echo "[DEMO] Loading Module"
sudo insmod "$MOD" || (echo "[ERROR] Failed insmod"; exit 1)

sleep 1
dmesg | tail -n 5

echo "[DEMO] Running CLI Test Mode"
python3 "$CLI" --test

echo "[DEMO] Unloading module"
sudo rmmod nxp_simtemp

echo "[DEMO] Test Complete"