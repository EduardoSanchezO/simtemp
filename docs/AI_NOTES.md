# AI Notes

## Sine Table Generation

The standard math library (`libm`) does not work in the Linux kernel because the kernel does not enable or preserve the floating-point unit (FPU) state.
As a result, functions like `sin()`, `cos()`, and `pow()` are unavailable in kernel space and should not be used.

To overcome this limitation, I implemented a sine-wave lookup table with the help of AI.

Each entry in this table represents a scaled sine value used to simulate a temperature signal in milli-degrees Celsius (m°C).

```c
static const int sine_table[SINE_TABLE_SIZE] = {
      0, 157, 313, 469, 624, 778, 931, 1082, 1231, 1379, 1524, 1667, 1807, 1945, 2080, 2211, 2339, 2463, 2583, 2699,
   2810, 2917, 3019, 3116, 3208, 3294, 3375, 3450, 3520, 3583, 3641, 3692, 3737, 3776, 3809, 3835, 3854, 3867, 3873, 3873,
   3867, 3854, 3835, 3809, 3776, 3737, 3692, 3641, 3583, 3520, 3450, 3375, 3294, 3208, 3116, 3019, 2917, 2810, 2699, 2583,
   2463, 2339, 2211, 2080, 1945, 1807, 1667, 1524, 1379, 1231, 1082, 931, 778, 624, 469, 313, 157, 0, -157, -313, -469,
  -624, -778, -931, -1082, -1231, -1379, -1524, -1667, -1807, -1945, -2080, -2211, -2339, -2463, -2583, -2699, -2810, -2917,
  -3019, -3116, -3208, -3294, -3375, -3450, -3520, -3583, -3641, -3692, -3737, -3776, -3809, -3835, -3854, -3867, -3873, -3873,
  -3867, -3854, -3835, -3809, -3776, -3737, -3692, -3641, -3583, -3520, -3450, -3375, -3294, -3208, -3116, -3019, -2917, -2810,
  -2699, -2583, -2463, -2339, -2211, -2080, -1945, -1807, -1667, -1524, -1379, -1231, -1082, -931, -778, -624, -469, -313, -157, 0
};
```

Initially, it was difficult to verify the correctness of the lookup table without a graphical visualization.

The AI-assisted generation helped approximate a clean sine shape, but further refinement is possible in the future.


# IOCTL Implementation

This project also implements an `ioctl()` interface for configuring and reading driver parameters.

I had never implemented an ioctl before, so I used AI assistance to understand how to handle arguments safely with `copy_from_user()` and `copy_to_user()`.

The handler function prototype is: 

```c
static long nxp_simtemp_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    struct simtemp_config cfg;
    ...
}

```

The driver supports two commands:

- S`IMTEMP_IOCTL_SET_CONFIG`: to set sampling and threshold parameters.

- `SIMTEMP_IOCTL_GET_CONFIG`: to retrieve the current configuration.

To validate my implementation, I created a Python test script that writes and reads these values via `ioctl()`:


```c
Configuración actual: sampling=1 ms, threshold=35000 m°C
Nueva configuración enviada: sampling=500 ms, threshold=42000 m°C
Configuración verificada: sampling=500 ms, threshold=42000 m°C
```

This confirmed that data was correctly transferred between user space and kernel space.

# GUI Visualization

AI was also used to generate a simple GUI for real-time temperature plotting.

The GUI visualizes both the raw and filtered temperature signals, updating dynamically as new samples are received from the driver.

This provided a quick and intuitive way to verify that:

- The simulated waveform follows the sine pattern.

- The `sampling_ms` parameter affects update frequency.

- Threshold events can be visually identified.

I validated the results visually by observing the waveform and confirming it matched the expected sine behavior with noise and threshold alerts.






