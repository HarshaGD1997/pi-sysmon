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

## Program structure

### Main loop

`main()` takes one CPU reading before the loop. Each round adds one new
reading and compares it with the previous one.

```mermaid
flowchart TD
    A["Register signal handlers<br/>SIGINT, SIGTERM → handle_signal"] --> B["previous = read_cpu_times()"]
    B -->|empty| X1["Print error, return 1"]
    B --> C{"keep_running?"}
    C -->|0| S["Print Stopped, return 0"]
    C -->|1| D["Sleep 1 second"]
    D --> E["current = read_cpu_times()"]
    E -->|empty| X2["Print error, return 1"]
    E -->|same CPU count| F["Clear the screen<br/>print_cpu(previous, current)<br/>print_temperature()<br/>print_memory()"]
    E -->|CPU count changed:<br/>skip this frame| R["previous = std::move(current)"]
    F --> R
    R -->|next round| C

    K["Ctrl+C or kill"] -.->|SIGINT / SIGTERM| H["handle_signal()<br/>keep_running = 0"]
    H -.->|read at the next check| C
```

The signal handler only sets the flag, because a signal can interrupt the
program at any point, even in the middle of printing. The loop sees the flag
at its next check, finishes normally and prints `Stopped`. That can take up
to a second, because the program is usually sleeping when the signal arrives.

### Calls and data flow

Each kernel file is read by one function in its own module, which returns a
C++ value. Only `main.cpp` prints.

```mermaid
flowchart LR
    subgraph kernel["Kernel files"]
        PS["/proc/stat"]
        TZ["/sys/class/thermal/thermal_zone0/temp"]
        MI["/proc/meminfo"]
    end
    subgraph modules["Modules"]
        RCT["read_cpu_times()"]
        CP["cpu_percentage(a, b)"]
        RT["read_cpu_temperature()"]
        RM["read_memory_info()"]
    end
    subgraph mainfile["main.cpp"]
        MAIN["main()"]
        PC["print_cpu()"]
        PT["print_temperature()"]
        PM["print_memory()"]
    end
    PS --> RCT
    RCT -->|"vector#lt;CpuTime#gt;"| MAIN
    MAIN -->|"previous, current"| PC
    CP -->|"double, 0 to 100"| PC
    TZ --> RT
    RT -->|"optional#lt;double#gt;"| PT
    MI --> RM
    RM -->|"optional#lt;MemInfo#gt;"| PM
```

`print_cpu()` calls `cpu_percentage()` once for each pair of matching cores.

| Function | Module | Reads | Returns | On failure |
|---|---|---|---|---|
| `read_cpu_times()` | `proc_stat` | `/proc/stat` | `std::vector<CpuTime>`, one entry per `cpu` line | Empty vector, and `main` exits with code 1 |
| `cpu_percentage(a, b)` | `proc_stat` | Nothing, it only calculates | `double` from 0 to 100 | `0.0` if a counter went backwards or no time passed |
| `read_cpu_temperature()` | `cpu_temp` | `/sys/class/thermal/thermal_zone0/temp` | `std::optional<double>` in °C | Empty optional, and `n/a` is shown |
| `read_memory_info()` | `proc_meminfo` | `/proc/meminfo` | `std::optional<MemInfo>` | Empty optional, and `n/a` is shown |

`std::optional` is used where a valid result could be any number, so no
special value can mean "failed". For example, 0 °C is a real temperature.

### Data structures

`CpuTime` (`proc_stat.hpp`) holds one `cpu` line of `/proc/stat`:

```text
CpuTime
├── label             "cpu", "cpu0" … "cpu3"
├── user, nice, system, idle, iowait,
│   irq, softirq, steal, guest, guest_nice      tick counters (unsigned long long)
├── idle_time()       idle + iowait
└── working_time()    user + nice + system + irq + softirq + steal
```

`guest` and `guest_nice` are left out of `working_time()` because the kernel
already counts them in `user` and `nice`.

One reading is a `std::vector<CpuTime>`, in the same order as the file:

```text
[0] cpu     total of all cores
[1] cpu0
[2] cpu1
[3] cpu2
[4] cpu3
```

`print_cpu()` pairs `previous[i]` with `current[i]`, so both readings must
have the same size. If a core goes offline or comes online, `main()` skips
that frame.

`MemInfo` (`proc_meminfo.hpp`):

```text
MemInfo
├── total_kb            MemTotal
├── available_kb        MemAvailable
├── used_kb()           total_kb − available_kb (0 if available is larger)
└── used_percentage()   used_kb ÷ total_kb × 100
```

`keep_running` (`main.cpp`) is a `volatile std::sig_atomic_t`, and it's
the only data that the signal handler and the loop share. `sig_atomic_t` is
written in one step, so it can't be seen half-written. `volatile` makes the
loop read it from memory every time instead of using a copy the optimiser kept.

## Possible next steps

- Disk usage with `statvfs()`
- Network traffic from `/proc/net/dev`
- Uptime and load average
- Command-line options such as `--interval` and `--once`
