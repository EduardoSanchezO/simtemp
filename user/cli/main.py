#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import struct
import datetime
import time

DEVICE = "/dev/nxp_simtemp"
SAMPLE_STRUCT = struct.Struct("<Q i I")  

def print_sample(ts_ns, temp_mC, flags):
    timestamp = datetime.datetime.utcnow().strftime("%Y-%m-%dT%H:%M:%S.%fZ")
    temp_C = temp_mC / 1000.0
    alert = 1 if (flags & 2) else 0
    print(f"{timestamp} temp={temp_C:.1f}C alert={alert}")

def main():
   
    with open(DEVICE, "rb", buffering=0) as dev:
        while True:
            data = dev.read(SAMPLE_STRUCT.size)
            if len(data) != SAMPLE_STRUCT.size:
                time.sleep(0.1)
                continue

            ts_ns, temp_mC, flags = SAMPLE_STRUCT.unpack(data)
            print_sample(ts_ns, temp_mC, flags)

if __name__ == "__main__":
    main()

