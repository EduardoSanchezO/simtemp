# NXP SIMTEMP Challenge

---

`nxp_simtemp` is a Linux kernel module that simulates a virtual temperature sensor device.
It generates periodic temperature samples based on a sine-wave pattern (and/or with noise and step) and exposes them to user space through a character device and sysfs interface.

The driver is implemented as a misc device, uses high-resolution timers (hrtimer) for periodic updates, and allows dynamic configuration of sampling rate, alert threshold, and signal mode.

---


## Features

- Simulated sensor using a precomputed sine lookup table.

- Modes of operation:
    - `0` — clean sine wave
    - `1` — sine wave + noise (±1°C)
    - `2` — step 43000 mC(default)

- Character device interface: /dev/nxp_simtemp

- Blocking/non-blocking reads returning binary samples.

- Event notification through `poll()` / `epoll()`:

    - `POLLIN` — new sample available

    - `POLLPRI` — threshold alert triggered

- Sysfs attributes for runtime configuration.

- High-resolution timer drives periodic updates.

- Thread-safe design via mutex-based synchronization.

- Self-contained driver — no hardware dependencies.

## Building and Installing

Requirements
- Kernel headers installed (`/lib/modules/$(uname -r)/build`)

- GNU toolchain (`make`, `gcc`)

- Root privileges for module loading

```bash 
cd kernel
make
sudo insmod nxp_simtemp.ko
ls /dev/nxp_simtemp
sudo rmmod nxp_simtemp
```
Logs
```bash
dmesg | grep nxp_simtemp
```

We expect 
```txt
nxp_simtemp: Module /dev/nxp_simtemp Correctly loaded
nxp_simtemp: Module Unloaded
```


## Kernel interface

### Character Device

Each read returns a packed binary structure:
```C
struct simtemp_sample {
    __u64 timestamp_ns;   //  timestamp
    __s32 temp_mC;        // milli Celsius
    __u32 flags;          // bit0=NEW_SAMPLE, bit1=THRESHOLD_CROSSED
} __attribute__((packed));
```
- Blocking read: waits for the next sample.
- Non-blocking read: returns `-EAGAIN` if no data is ready.
- poll/epoll: wakes up when new data or alert events occur.

### Sysfs Attributes

Available under `/sys/class/nxp_simtemp/nxp_simtemp` and grouped using `ATTRIBUTE_GROUPS(simtemp)`.

| Attribute      | Type | Description                                  |
| -------------- | ---- | -------------------------------------------- |
| `sampling`  | RW   | Sampling interval in ms            |
| `threshold` | RW   | Alert threshold in mC                  |
| `mode`         | RW   | Operation mode: `sine`, `noisy-sine`, or `step` |
| `stats`        | RO   | Counters (samples, alerts)       |

For example: 

```bash
echo 100 > /sys/class/nxp_simtemp/nxp_simtemp/sampling
echo 45000 > /sys/class/nxp_simtemp/nxp_simtemp/threshold
echo 1 > /sys/class/nxp_simtemp/nxp_simtemp/mode
cat /sys/class/nxp_simtemp/nxp_simtemp/stats
```
You need sudo permmisions!!!

Output

```txt
samples=237 alerts=237
```
### IOCTL Interface

Optional binary configuration via `ioctl()` defined in `nxp_simtemp_ioctl.h`:
```c
#define SIMTEMP_IOCTL_MAGIC 't' 

struct simtemp_config {
    unsigned int sampling_ms;
    int threshold_mC;
};


#define SIMTEMP_IOCTL_SET_CONFIG _IOW(SIMTEMP_IOCTL_MAGIC, 1, struct simtemp_config)
#define SIMTEMP_IOCTL_GET_CONFIG _IOR(SIMTEMP_IOCTL_MAGIC, 2, struct simtemp_config)

```

## Internal Architecture

Data Generation
- Uses a 200-entry sine lookup table (`sine_table[]`) to simulate periodic thermal behavior around a 43C base.

- Adds pseudo-random noise for mode 1 using `prandom_u32()`.

- Produces results in milli-degrees Celsius (e.g., 43000 = 43.0 C).

- Each generated sample is pushed into a ring buffer protected by a mutex.

Timer and Events

- `hrtimer` scheduled at `sampling_ms` intervals.

- On each tick:

    - New sample generated and queued.

   - hreshold flag evaluated.

    - Wait queue ( `wait_event_interruptible()`) woken.

- Supports continuous operation with `HRTIMER_RESTART` return.

Concurrency and Safety

- Mutex (`simdev.lock`) protects shared fields (`head`, `tail`, `count`, etc.).

- Wait queue (`simdev.wq`) enables blocking reads and `poll()` wakeups.

- Handles clean teardown through `hrtimer_cancel()` and deregistration of all interfaces.


### Device Tree Binding & Matching

Although the current implementation is self-contained and does not use Device Tree bindings, the driver can be easily adapted to support DT-based instantiation on NXP i.MX or QEMU ARM platforms.

Proposed Binding

```dts
simtemp0: simtemp@0 {
    compatible = "nxp,simtemp";
    sampling-ms = <100>;
    threshold-mC = <45000>;
    mode = <1>;           // optional: 0=sine,1=noisy,2=step
    status = "okay";
};
```
Proposed matching Table

```c
static const struct of_device_id nxp_simtemp_of_match[] = {
    { .compatible = "nxp,simtemp" },
    {}
};
MODULE_DEVICE_TABLE(of, nxp_simtemp_of_match);
```

The driver’s `platform_driver` structure would reference this table:

```c
static struct platform_driver nxp_simtemp_driver = {
    .probe  = nxp_simtemp_probe,
    .remove = nxp_simtemp_remove,
    .driver = {
        .name = "nxp_simtemp",
        .of_match_table = nxp_simtemp_of_match,
    },
};
```
When the kernel parses the Device Tree:
- The node with `compatible = "nxp,simtemp"` matches this table.

- `nxp_simtemp_probe()` is called, where the properties `sampling-ms` and `threshold-mC` are read using `of_property_read_u32()`.

- The rest of the initialization sequence mirrors the current `simtemp_init()`.

### Limitations

- Single instance only (no multi-sensor support).

- Not power-management aware (no suspend/resume).

- Currently DT-agnostic — DT matching shown for future scalability.

## User Space Applications

### Command-Line Interface (CLI)

The CLI application provides an interactive command-line tool to configure, read, and test the `nxp_simtemp` virtual temperature sensor through:

- The sysfs interface (`/sys/class/nxp_simtemp/nxp_simtemp/`)

- The character device (`/dev/nxp_simtemp`)

- The `poll/select` event mechanism for continuous sample streaming

It also includes a test mode that automatically verifies threshold alert functionality within two sampling periods.

Execute the following line

```bash
sudo python3 user/cli/main.py [options]
```

OPtions

| Option             | Description                         |
| ------------------ | ----------------------------------- |
| `--sampling <ms>`  | Set sampling period in ms |
| `--threshold <mC>` | Set alert threshold in mC     |
| `--test`           | Run automated alert test and exit   |


Example: 

```bash
sudo python3 main.py --sampling 500 --threshold 42000
```
```txt
2025-11-06T22:58:13.363222Z temp=43.0C alert=1
```

```bash
sudo python3 main.py --test
```

```txt
[TEST] Running a test
2025-11-06T22:59:12.038175Z temp=43.0C alert=1
[TEST] PASS ALERT TEST
```

How It Works

1. Sysfs Configuration

- Writes user-defined values into `/sys/class/nxp_simtemp/nxp_simtemp/sampling`, `/threshold`, etc.

- Reads back to confirm settings.

2. Reading Data

- Opens `/dev/nxp_simtemp` for blocking reads.

- Uses `select.select()` to wait for available data.

- Each record (16 bytes) is unpacked using Python’s `struct`:
```python
struct.unpack("Q i I", data)
```

3. Alert Events

- Bit 1 (`0x2`) of the `flags` field indicates a threshold-crossed event.

- When present, `alert=1` is printed in the console output.

4. Test Mode

- Forces threshold to 30000 mC.

- Waits up to 2× the sampling period for an alert event.

- Returns exit code 0 on success, non-zero on failure.


## Graphical User Interface (GUI)

Dependencies:
```bash
cd user/gui
pip install -r requirements.txt
```
The GUI application provides a visual dashboard to monitor, configure, and visualize the virtual temperature sensor in real-time.

It combines a clean Tkinter interface with a Matplotlib live plot and basic user controls for sampling rate, threshold, and mode.

GUI Design was build with tkinter design and Figma. 

![alt text](../video&images/image_1.png)

Features

- Real-time temperature chart (raw + filtered)

- Exponential smoothing filter (configurable alpha)

- Live temperature display with color-coded alerts

- Play/Stop ▶ button for start/stop data capture

- Editable text fields for:

    - Sampling period (ms)

    - Threshold (mC)

    - Mode (`0=sine`, `1=noisy`, `2=step`)

- Automatic sysfs updates when user starts capture

- Alert indicator circle:

    - 🍏— Normal

    - 🍎 — Threshold crossed

```bash
sudo python3 user/gui/main.py
```
Enter desired parameters (Sampling, Threshold, Mode).

FUnction Details

| Component              | Description                                               |
| ---------------------- | --------------------------------------------------------- |
| `SimTempApp`           | Main Tkinter window class                                 |
| `_loop_read()`         | Threaded read loop using `select()` on `/dev/nxp_simtemp` |
| `_update_widgets()`    | Updates temperature text and alert indicator              |
| `_update_plot()`       | Redraws temperature graph dynamically                     |
| `exp_filter()`         | Exponential smoothing filter for noise reduction          |
| `_setup_left_panel()`  | GUI left panel: text + indicator + start/stop             |
| `_setup_right_panel()` | GUI right panel: editable configuration fields            |
| `_setup_plot()`        | Initializes Matplotlib canvas embedded in Tkinter         |


## LImitations 

- No GUI error dialog; console logs display errors.

- Requires root or group permission for `/dev/nxp_simtemp`.

- Not optimized for high-frequency sampling (<50 ms).

- Graph window is fixed-size (1100×460).

## Build and Demo

### Build.sh

```bash
cd scripts
./build.sh
```

Result:

```txt
[BUILD] Kernel headers: /lib/modules/5.4.0-150-generic/build
make: Entering directory '/usr/src/linux-headers-5.4.0-150-generic'
  Building modules, stage 2.
  MODPOST 1 modules
make: Leaving directory '/usr/src/linux-headers-5.4.0-150-generic'
[BUILD] Kernel module built at /home/vboxuser/Documents/simtemp/kernel/simtemp.ko
[BUILD] Checking Python CLI
[BUILD] CLI OK
[BUILD] Done!
```

### Demo

This script loads the `nxp_simtemp` kernel module, runs the CLI’s test mode to validate the alert mechanism, and cleanly unloads the module.

```bash
cd scripts
sudo su
./run_demo.sh
```
Result
```txt
[DEMO] Loading Module
[ 1143.415625] nxp_simtemp: Module /dev/nxp_simtemp Correctly loaded 
[ 1149.723005] nxp_simtemp: Module Unloaded
[ 1158.188084] nxp_simtemp: Module /dev/nxp_simtemp Correctly loaded 
[ 1159.276589] nxp_simtemp: Module Unloaded
[ 1194.086378] nxp_simtemp: Module /dev/nxp_simtemp Correctly loaded 
[DEMO] Running CLI Test Mode
[TEST] Running a test
2025-11-07T01:36:11.833561Z temp=43.0C alert=1
[TEST] PASS ALERT TEST
[DEMO] Unloading module
[DEMO] Test Complete
```

## Unit Testing

All tests are located in the `tests/` directory and are meant to be executed after successfully building the kernel module with `scripts/build.sh`.

This suite performs both functional and integration-level validation:

- Confirms kernel module load/unload behavior

- Verifies sysfs attributes and read/write persistence

- Validates `/dev/nxp_simtemp` event streaming

- Executes the CLI in test mode to confirm threshold alerts

- Ensures clean teardown and reload cycles

### Requirements 

```bash
sudo apt install -y python3 python3-pytest
```

The driver and CLI are validated using a Pytest-based test suite.

Each test ensures correct operation of:

- Sysfs configuration

- Character device read path

- CLI alert detection

- Module load/unload behavior

```bash
cd tests
sudo pytest-3 -v unit_test.py
```

Result: 
```txt 
============================= test session starts ==============================
platform linux -- Python 3.6.9, pytest-3.3.2, py-1.5.2, pluggy-0.6.0 -- /usr/bin/python3
cachedir: .cache
rootdir: /home/vboxuser/Documents/simtemp/tests, inifile:
collected 5 items                                                              

unit_test.py::test_sysfs_attributes_exist PASSED                         [ 20%]
unit_test.py::test_sysfs_rw_operations PASSED                            [ 40%]
unit_test.py::test_cli_test_mode_pass PASSED                             [ 60%]
unit_test.py::test_device_read_event PASSED                              [ 80%]
unit_test.py::test_unload_reload_cycle PASSED                            [100%]

=========================== 5 passed in 1.69 seconds ===========================
```

