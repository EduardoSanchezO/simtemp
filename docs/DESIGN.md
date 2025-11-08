# Problem Solving Write up

## Kernel Module 

- Init: module sets up device, sysfs, misc device, and starts timer.

- Timer Fires: generates synthetic temperature sample and  pushes into ring buffer.

- User Read: process blocks on `read()` until timer callback wakes it and retrieves sample.

- Sysfs Writes: user adjusts sampling rate, threshold, or mode in real-time.

- Alerts: when temperature ≥ threshold, `poll()` signals an alert event (POLLPRI).

- Exit: timer stopped, device unregistered, memory freed.

A UML(Unified Modeling Language) class diagram is shown bellow (Made in PlantUML)

![alt text](../video&images/image_2.png)

In C not exits classes but the UML diagram is only to represent logical modules, structs and functions groups. (Communicating Purpose) 

## System Architecture

A kernel module generates periodic temperature samples using a sine-wave with optional noise.

The data is exposed to user space through `/dev/nxp_simtemp` and `/sys/class/nxp_simtemp/nxp_simtemp`.


A high-resolution timer triggers sample generation at a configurable rate.


The core structure `simtemp_dev` stores samples, configuration, and synchronization data.


A CLI tool (`main.py`) reads samples and controls the device via ioctl and poll.

A GUI application (`main.py`) provides real-time visualization and tuning through sysfs.


Sysfs attributes (`sampling`, `threshold`, `mode`, `stats`) allow runtime adjustments.


Alerts are generated when temperatures exceed thresholds and signaled to user space.


Together, these components emulate a fully functional, configurable temperature sensor.

A Plant UML Diagram is shown below:

![alt text](../video&images/image_3.png)

## Questions

1. **Locking choices:** Where do you use spinlocks vs mutexes and why?

I would use spinlocks inside interrupt handlers or short critical sections, such as the timer callback, where sleeping is not allowed.
Using a mutex in that context would cause a kernel crash (since it may sleep).

I would use mutexes in code that runs in process context (user or kernel threads), such as sysfs store/show handlers or read/write/ioctl operations from user space.
Mutexes are safe there because those paths can sleep.

2. **API trade‑offs:** Why use `ioctl` vs `sysfs` for control/eventing here. 

`ioctl` is ideal for binary operations such as passing structs, flags, or control commands directly between user space and the driver.

`sysfs` is better for exposing simple attributes or state variables as text files (e.g. `/sys/class/nxp_simtemp/nxp_simtemp`).
This makes it easy for both CLI tools and GUI applications to monitor or adjust configuration values using standard file I/O. 


3. **Device Tree mapping:** How does `compatible` and properties map to `probe()`? Defaults if DT is missing.


Each Device Tree node defines a `compatible` string (e.g. `"nxp,simtemp"`), which the kernel uses to bind the node to a matching driver.
During boot, the kernel’s DT parser matches this string against the driver’s `of_match_table` and calls its `probe()` function.

If the Device Tree node is missing, the kernel will not call `probe()`, so the driver must be loaded manually and fall back to default configuration values.