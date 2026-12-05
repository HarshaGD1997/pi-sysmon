# pi-sysmon

A small terminal system monitor for the Raspberry Pi, written in C++17.

It refreshes every second and shows CPU usage for each core, the CPU
temperature and memory usage. It reads everything directly from the Linux
`/proc` and `/sys` files, with no external libraries.

I'm building it to learn Linux systems programming.

## Example output

```text
cpu   :   4.7 %
cpu0  :   5.9 %
cpu1  :   2.0 %
cpu2  :   5.0 %
cpu3  :   4.0 %
temp  :  28.7 C
mem   :  17.6 % (2.8 / 15.8 GiB)

Press Ctrl+C to stop
```

## Requirements

- Linux (it reads `/proc` and `/sys`)
- `g++` with C++17 support, and `make`

Developed and tested on a Raspberry Pi 5 with Raspberry Pi OS and g++ 14.

## Build and run

```bash
make            # debug build, with AddressSanitizer and UBSan
make release    # optimised build
make run        # build the debug version and run it
make clean      # remove all build output
```

Each mode builds into its own folder:

```bash
./build/debug/pi-sysmon
./build/release/pi-sysmon
```

Stop it with **Ctrl+C**, or send it `SIGTERM` (for example
`pkill -TERM pi-sysmon`). Either one finishes the current refresh and exits
cleanly.

## How it works

| Value | Source | Method |
|---|---|---|
| CPU usage | `/proc/stat` | Two readings one second apart. Usage is the share of the elapsed time spent working rather than idle. |
| Temperature | `/sys/class/thermal/thermal_zone0/temp` | One reading, in millidegrees Celsius (`30900` = 30.9 °C) |
| Memory | `/proc/meminfo` | `MemTotal` minus `MemAvailable`, the same "used" figure that `free` reports |

**CPU usage**
- The kernel counts time in ticks (1/100 s) for each kind of work: user,
  system, idle, iowait and others.
- The counters only increase, so the program subtracts the previous reading
  from the current one.
- Idle time is `idle + iowait`. Busy time is
  `user + nice + system + irq + softirq + steal`.

**Memory:** `MemAvailable` is used instead of `MemFree`, because Linux fills
spare RAM with file cache that it can give back when programs need it.

**Ctrl+C:** a signal handler only sets a `volatile std::sig_atomic_t` flag,
and the main loop checks that flag.

## Project layout

```text
src/
  main.cpp           refresh loop, signal handling and display
  proc_stat.*        reads /proc/stat and calculates CPU usage
  cpu_temp.*         reads the CPU temperature from /sys
  proc_meminfo.*     reads /proc/meminfo
experiment/          small test programs
Makefile
```

## Possible next steps

- Disk usage with `statvfs()`
- Network traffic from `/proc/net/dev`
- Uptime and load average
- Command-line options such as `--interval` and `--once`
