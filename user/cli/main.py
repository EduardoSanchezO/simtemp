#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import struct
import datetime
import time
import os
import sys
import select
import argparse

DEVICE = "/dev/nxp_simtemp"
SYSFS_PATH = "/sys/class/nxp_simtemp/nxp_simtemp" 

def print_sample(ts_ns, temp_mC, flags):
    timestamp = datetime.datetime.utcnow().strftime("%Y-%m-%dT%H:%M:%S.%fZ")
    temp_C = temp_mC / 1000.0
    alert = 1 if (flags & 2) else 0
    print(f"{timestamp} temp={temp_C:.1f}C alert={alert}")

def write_sysfs(attr, value):
    path = f"{SYSFS_PATH}/{attr}"
    try:
        with open(path, "w") as f:
            f.write(str(value))
    except Exception as e:
        print(f"[ERROR] Failed to write {path}: {e}")
        sys.exit(1)

def read_sysfs(attr):
    path = f"{SYSFS_PATH}/{attr}"
    try:
        with open(path, "r") as f:
            return f.read().strip()
    except Exception as e:
        print(f"[ERROR] Failed to read {path}: {e}")
        sys.exit(1)

def read_samples(fd):
    while True:
        r, _, _ = select.select([fd], [], [])
        if r:
            data = os.read(fd, 16)
            if len(data) != 16:
                print("[WARN] Reading from /dev/nxp_simtemp")
                continue
            ts, temp, flags = struct.unpack("Q i I", data)
            print_sample(ts, temp, flags)

def run_test_mode():
    print("[TEST] Running a test")

    write_sysfs("threshold", 30000)
    sampling_ms = int(read_sysfs("sampling"))
    timeout_s = 2 * (sampling_ms / 1000.0)

    fd = os.open(DEVICE, os.O_RDONLY)
    start = time.time()

    while time.time() - start < timeout_s:
        r, _, _ = select.select([fd], [], [], timeout_s)
        if not r:
            print("[TEST] FAILED ALRRT TEST")
            os.close(fd)
            sys.exit(1)
        data = os.read(fd, 16)
        ts, temp, flags = struct.unpack("Q i I", data)
        if flags & 2:
            print_sample(ts, temp, flags)
            print("[TEST] PASS ALERT TEST")
            os.close(fd)
            sys.exit(0)

    os.close(fd)
    print("[TEST] FAIL NO ALERT W 2 PERIODS")
    sys.exit(1)



def main():
   
    parser = argparse.ArgumentParser(description="NXP SIMTEMP CLI")
    parser.add_argument("--sampling", type=int, help="Set sampling period in ms")
    parser.add_argument("--threshold", type=int, help="Set alert threshold in mC")
    parser.add_argument("--test", action="store_true", help="Run alert test mode and exit")
    
    args = parser.parse_args()
    if args.sampling:
        print(f"[INFO] Setting sampling = {args.sampling}\n")
        write_sysfs("sampling", args.sampling)

    if args.test:
        run_test_mode()
        return
    print(f"[INFO] Reading from {DEVICE}\n")
    print(f"[INFO] Sampling every {read_sysfs('sampling')} ms, threshold {read_sysfs('threshold')} mC\n")

    fd = os.open(DEVICE, os.O_RDONLY)
    try:
        read_samples(fd)
    except KeyboardInterrupt:
        print("[INFO] Exit")
    finally:
        os.close(fd)


if __name__ == "__main__":
    main()

