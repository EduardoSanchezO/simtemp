#!/bin/bash
set -e 
KDIR="/lib/modules/$(uname -r)/build"
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"

echo "[BUILD] Kernel headers: $KDIR"
if [ ! -d "$KDIR" ]; then
    echo "[ERROR] Kernel headers not found at $KDIR"
    exit 1
fi
make -C "$KDIR" M="$ROOT_DIR/kernel" modules

echo "[BUILD] Kernel module built at $ROOT_DIR/kernel/nxp_simtemp.ko"

echo "[BUILD] Checking Python CLI"
CLI="$ROOT_DIR/user/cli/main.py"
if [ -f "$CLI" ]; then
    python3 -m py_compile "$CLI"
    echo "[BUILD] CLI OK"
else
    echo "[WARN] CLI not found at $CLI"
fi

echo "[BUILD] Done!"


