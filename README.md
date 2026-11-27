# OS Kernel and Multithreading Simulator

**CS4448 Final Project | Troy University | Fall 2026**

## Project Overview

This C++ project simulates fundamental operating system kernel operations and compares the execution of two CPU scheduling modules in single-threaded and multithreaded environments. It demonstrates how processes are scheduled, dispatched, and transitioned between states, as well as how user-level and kernel-level threads differ in execution behavior.

## Project Requirements

1. Simulate the following processes of the kernel of an O.S :
- Dispatching, scheduling, transitioning
- Dispatching following a round-robin technique and priority
- Change the status of the process accordingly

2. Simulate a single-threaded and multithreaded environment.
- Execute the simulation program in step 1.
- Create two ULT threads of the different modules of the program created in Part 1. You can use  JAVA , C or C++ and run them at the same time. Show the results of executing the 2 threads.
- Define the KLT with API (You can use POSIX API if using C). Compare execution in terms of time. When running your simulation in the 3 environments.  

3. Describe in your own words with all possible details, the process execution in SOLARIS of a program that generate several processes and several threads in a multicore system.

## What We Have Accomplished

- Implemented **Round Robin Scheduling** with a configurable time quantum and a FIFO ready queue.
- Implemented **Non-preemptive Priority Scheduling** with priority-based process selection.
- Simulated the five process states: `NEW`, `READY`, `RUNNING`, `BLOCKED`, and `TERMINATED`.
- Implemented process dispatching, quantum expiration, I/O blocking, I/O completion, process termination, and CPU idle handling.
- Created two independent scheduling modules that can be reused in all three execution environments.
- Implemented cooperative ULT scheduling using Windows Fibers on Windows and `ucontext` on supported Linux systems.
- Implemented KLT execution using the C++ `std::thread` API and `join()` for thread synchronization.
- Used separate output buffers for each module to keep simulation results readable.
- Implemented execution-time measurement using `std::chrono::steady_clock` and a comparison table.

The simulated processes are C++ objects, not actual OS processes. The ULTs and KLTs execute the scheduling modules rather than create real processes.

## Project Structure

| File | Description |
| --- | --- |
| `main.cpp` | Program entry point, threading environments, and execution-time comparison. |
| `Process.h` (or `SimulatedProcess.h` if the header was renamed) | Simulated process model, attributes, and states. |
| `Round_Robin.h` | Round Robin scheduling and process transitions. |
| `Priority_Scheduling.h` | Non-preemptive Priority Scheduling and process transitions. |

## Build and Run

**Requirements**: a C++17 compiler with thread support (such as GCC) and a supported platform. Keep all source and header files in the same directory, with filenames matching their `#include` directives.

On Windows, using MSYS2/MinGW-w64 and PowerShell:

```powershell
g++ -std=c++17 -Wall -Wextra -pthread main.cpp -o simulator.exe
.\simulator.exe
```

On Linux:

```bash
g++ -std=c++17 -Wall -Wextra -pthread main.cpp -o simulator
./simulator
```

The main menu provides the following options:

```text
1. Round Robin Scheduling
2. Priority Scheduling
3. Run and compare single-threaded, ULT, KLT
4. Exit
```

> To run the comparison directly, use `.\simulator.exe --compare` on Windows or `./simulator --compare` on Linux.

## Execution-Time Comparison

Example results from one Linux test of the shared multithreading implementation, with a 10 ms simulated delay per CPU tick:

| Environment | Elapsed time |
| --- | ---: |
| Single-threaded | 242.39 ms |
| Two ULTs | 243.23 ms |
| Two KLTs | 121.85 ms |

The single-threaded environment executes both modules sequentially. The ULT environment interleaves their execution on one kernel thread, while the KLT environment allows the two workers to execute concurrently and overlap their waiting periods.

These results demonstrate the differences between the execution environments for this delay-based workload. They do not establish general CPU-bound performance. The actual times is always changed depending on the system, and the current timer includes KLT creation but excludes ULT creation.

## Conclusion

Through this project, our team applied operating system concepts to a working C++ simulation and demonstrated the relationship between CPU scheduling, process state management, context switching, and multithreading. The project also provides a practical comparison of sequential execution, cooperative user-level scheduling, and OS-managed threading.
