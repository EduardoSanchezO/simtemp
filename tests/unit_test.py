#!/usr/bin/env python3

import os
import subprocess
import time
import struct
import select
import pytest

SYSFS = "/sys/class/nxp_simtemp/nxp_simtemp"
DEV = "/dev/nxp_simtemp"
CLI = os.path.join(os.path.dirname(__file__), "../user/cli/main.py")

def is_module_loaded():
    try:
        out = subprocess.check_output(["lsmod"], universal_newlines=True)
        return "nxp_simtemp" in out
    except Exception:
        return False
    

def load_module():

    mod_path = os.path.join(os.path.dirname(__file__), "../kernel/nxp_simtemp.ko")
    try:
        out = subprocess.check_output(["lsmod"], universal_newlines=True)
        if "nxp_simtemp" in out:
            print("[INFO] nxp_simtemp Module already Loaded, skipping insmod")
            return
    except subprocess.CalledProcessError:
        pass

    print("[INFO] Loading nxp_simtemp Module")
    subprocess.run(["sudo", "insmod", mod_path], check=True)
    time.sleep(0.5)


def unload_module():
    if is_module_loaded():
        subprocess.run(["sudo", "rmmod", "nxp_simtemp"], check=True)
        time.sleep(0.5)


@pytest.fixture(scope="module", autouse=True)
def setup_module():

    load_module()
    yield
    unload_module()


def test_sysfs_attributes_exist():
    for attr in ["sampling", "threshold", "mode", "stats"]:
        path = os.path.join(SYSFS, attr)
        print(path)
        assert os.path.exists(path), f"Missing Sysfs attr: {attr}"


def test_sysfs_rw_operations():

    sampling = os.path.join(SYSFS, "sampling")
    with open(sampling, "w") as f:
        f.write("200\n")
    with open(sampling, "r") as f:
        val = int(f.read().strip())
    assert val == 200, "Sampling Value not Persist"


def test_cli_test_mode_pass():

    result = subprocess.run(
        ["sudo", "python3", CLI, "--test"],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        universal_newlines=True,
        timeout=10,
    )
    print(result.stdout)
    print(result.stderr)
    assert "PASS" in result.stdout, "CLI Test Mode not Detect Alert"


def test_device_read_event():
    fd = os.open(DEV, os.O_RDONLY)
    r, _, _ = select.select([fd], [], [], 2.0)
    assert r, "Timeout from /dev/nxp_simtemp"
    data = os.read(fd, 16)
    ts, temp, flags = struct.unpack("Q i I", data)
    os.close(fd)
    assert abs(temp) > 0, "Temperature Invalid"
    assert flags & 1, "Missing NEW_SAMPLE flag"


def test_unload_reload_cycle():
    unload_module()
    assert not is_module_loaded()
    load_module()
    assert is_module_loaded()
