# ADDITIONAL DOCUMENT FOR FINAL PROJECT
## `<windows.h>`
- `<windows.h>` is a Windows-specific header file for C and C++ that contains declarations for all functions,
  data types, and macros in the Windows API (WinAPI)
- It acts as a bridge allowing your program to interact directly with the Windows OS
### `<windows.h>` for Multithreading
- This is the alternative library for `<thread>`
    + `CreateThread()`: Spawns a new thread to run a specific function concurrently alongside the main thread.
    + `WaitForSingleObject()`: Blocks the calling thread until the target thread finishes execution.
    + `CloseHandle()`: Releases the system resources associated with the thread handle once the thread has
      finished its work, preventing memory leaks.
    + `CRITICAL_SECTION` / `CreateMutex()`: Provides synchronization mechanisms to lock shared resources,
      ensuring two threads do not corrupt data by modifying the same variable at the exact same time.

## Changes from part 1 to part 2
1. Still keep the structure of part 1, but distribute them into 3 different environments:
    + Single-threaded
    + 2 ULTs
    + 2 KLTs
   As well as computing execution duration time for comparison among them.
2. Modify run method of RR and PS to work with dynamic arrivalTime (formerly only work with `arrivalTime = 0`).
3. Changing class Process to SimulatedProcess because:
    + The project requires us to change the state of the process.
    + Process and Thread have different purposes inside OS (Process for resource management, Thread for
      Scheduling & Dispatching), so basically Process cannot stay inside Thread in our system.
4. The system is compatible for both Window and Linux since they have different libraries as API to work with the OS.

> Terminal command to run the project on MacOS<br>

`clang++ -std=c++17 -D_XOPEN_SOURCE=700 -Wall -Wextra \
-pthread -Iinclude src/main.cpp -o build/os_simulator`