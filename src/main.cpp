#include <array>
#include <chrono>
#include <cstring>
#include <functional>
#include <iomanip>
#include <iostream>
#include <pthread.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>

#else
// ----- LINUX -----
#include <ucontext.h>

#endif

#include "SimulatedProcess.h"
#include "Round_Robin.h"
#include "Priority_Scheduling.h"

using namespace std;

// Measure elapsed time by single clock
using Clock = chrono::steady_clock;
// Time quantum definition for Round Robin
constexpr int QUANTUM = 2;
// The actual latency for each simulated CPU tick
constexpr auto TICK_DELAY = chrono::milliseconds(10);
// The stack size requested for each ULT (= 64 KiB)
constexpr size_t ULT_STACK_SIZE = 64 * 1024;

vector<SimulatedProcess> createProcesses() {
    vector<SimulatedProcess> processes;
    processes.emplace_back(1, 1, 5, 2);
    processes.emplace_back(2, 3, 3, 1);
    processes.emplace_back(3, 7, 4, 3);
    processes[0].ioRequestAt = 3;
    processes[0].ioDuration = 8;
    return processes;
}

void simulatedCpuTick() {
    // A fixed workload makes the timing difference easy to observe.
    this_thread::sleep_for(TICK_DELAY);
}

void runModule(
    int module,
    ostream& out,
    bool yieldAfterTick = false,
    const function<void()>& yieldFunction = [] {}
) {
    // The Callback Function passes to running function of RR or PS
    auto tick = [=]() {
        simulatedCpuTick(); // Start sleeping for 10ms
        if (yieldAfterTick) {
            yieldFunction();
        }
    };

    if (module == 0) {
        out << "Algorithm: Round Robin (quantum = " << QUANTUM << ")\n";
        RoundRobin::run(createProcesses(), QUANTUM, out, tick);
    } else {
        out << "Algorithm: Priority Scheduling\n";
        PriorityScheduling::run(createProcesses(), out, tick);
    }
}

struct RunResult {
    double milliseconds;
    array<string, 2> logs;
};

// Part 2.1 - Single-threaded Environment
RunResult runSingleThreaded() {
    // Create an array with TWO output streams
    // stream[0] = RR output
    // stream[1] = PS output
    array<ostringstream, 2> streams;
    // Save the initial time into the variable start
    const auto start = Clock::now();
    // Run RR first, then PS
    runModule(0, streams[0]);
    runModule(1, streams[1]);
    // Save the ending time into the variable end
    const auto end = Clock::now();
    return {
        chrono::duration<double, milli>(end - start).count(),
        {streams[0].str(),
         streams[1].str()}
    };
}

// Part 2.2 - ULT Environment
// User-level threads: cooperative contexts sharing one kernel thread.
/*
- Create an execution context containing necessary information to stop and continue an operated thread
- Including stack and CPU status suitable for context switching operation.
- Each ULT has
    + Execution Context
    + Stack
    + Round Robin local variables
- Thanks to their separate stacks, each alg can stop in the middle of the function without losing local
  variables such as: currentTime, remainingTime, and usedQuantum
*/
#ifdef _WIN32
void* ultSchedulerContext = nullptr;
array<void*, 2> ultContexts;

// Checking whether the ULT (RR for 0 and PS for 1) has finished or not
array<bool, 2> ultFinished;
// Output stream of the 2 ULTs
array<ostringstream, 2> ultStreams;
// Index of the ULT currently running
int currentUlt = -1;

// Yield for another ULT to execute by operate Cooperative Context Switching
void ultYield() {
    // For Window OS, it becomes fiber instead of thread since fiber relies on the users,
    // programmers literally don't have to switch from User-mode to Kernel-mode
    SwitchToFiber(ultSchedulerContext);
}

#else
ucontext_t ultSchedulerContext;
array<ucontext_t, 2> ultContexts;
array<array<char, ULT_STACK_SIZE>, 2> ultStacks;

// Checking whether the ULT (RR for 0 and PS for 1) has finished or not
array<bool, 2> ultFinished;
// Output stream of the 2 ULTs
array<ostringstream, 2> ultStreams;
// Index of the ULT currently running
int currentUlt = -1;

// Yield for another ULT to execute by operate Cooperative Context Switching
void ultYield() {
    if (swapcontext(&ultContexts[currentUlt], &ultSchedulerContext) == -1) {
        throw runtime_error("ULT swapcontext failed");
    }
}
#endif

// Round Robin
void roundRobinUltEntry() {
    // Start running RR
    runModule(0, ultStreams[0], true, ultYield);
    // Finished RR
    ultFinished[0] = true;
}

// Priority Scheduling
void priorityUltEntry() {
    // Start running PS
    runModule(1, ultStreams[1], true, ultYield);
    // Finished PS
    ultFinished[1] = true;
}

#ifdef _WIN32
// Normal function follows the structure required for Windows Fiber API
void CALLBACK roundRobinUltFiber(void*) {
    roundRobinUltEntry();
    SwitchToFiber(ultSchedulerContext);
}
void CALLBACK priorityUltFiber(void*) {
    priorityUltEntry();
    SwitchToFiber(ultSchedulerContext);
}
#endif

#ifdef _WIN32
RunResult runUserLevelThreads() {
    ultFinished = {false, false};
    // Clear all the context within the ultStreams
    for (auto& stream : ultStreams) {
        stream.str("");
        stream.clear();
    }


    ultSchedulerContext = ConvertThreadToFiber(nullptr);
    LPFIBER_START_ROUTINE entries[2] = {
        roundRobinUltFiber,
        priorityUltFiber
    };
    for (int i = 0; i < 2; ++i) {

        ultContexts[i] = CreateFiber(
            ULT_STACK_SIZE,
            entries[i],
            nullptr
        );
    }

    // Begin running 2 ULTs
    const auto start = Clock::now();
    int next = 0;
    while (!ultFinished[0] || !ultFinished[1]) {
        if (!ultFinished[next]) {
            currentUlt = next;

            SwitchToFiber(ultContexts[next]);
        }
        // Change the index to the other ULT by differentiating 1 with next
        next = 1 - next;
    }
    const auto end = Clock::now();
    return {chrono::duration<double, milli>(end - start).count(),
            {ultStreams[0].str(), ultStreams[1].str()}};
}

#else
RunResult runUserLevelThreads() {
    ultFinished = {false, false};
    // Clear all the context within the ultStreams
    for (auto& stream : ultStreams) {
        stream.str("");
        stream.clear();
    }

    void (*entries[2])() = {roundRobinUltEntry, priorityUltEntry};
    for (int i = 0; i < 2; ++i) {

        if (getcontext(&ultContexts[i]) == -1) {
            throw runtime_error("getcontext failed");
        }
        ultContexts[i].uc_stack.ss_sp = ultStacks[i].data();
        ultContexts[i].uc_stack.ss_size = ultStacks[i].size();
        ultContexts[i].uc_stack.ss_flags = 0;
        ultContexts[i].uc_link = &ultSchedulerContext;
        makecontext(&ultContexts[i], entries[i], 0);
    }

    // Begin running 2 ULTs
    const auto start = Clock::now();
    int next = 0;
    while (!ultFinished[0] || !ultFinished[1]) {
        if (!ultFinished[next]) {
            currentUlt = next;

            if (swapcontext(&ultSchedulerContext, &ultContexts[next]) == -1) {
                throw runtime_error("Scheduler swapcontext failed");
            }
        }
        // Change the index to the other ULT by differentiating 1 with next
        next = 1 - next;
    }
    const auto end = Clock::now();
    return {chrono::duration<double, milli>(end - start).count(),
            {ultStreams[0].str(), ultStreams[1].str()}};
}
#endif

// Part 2.3 - KLT Environment
// Kernel-level threads: two POSIX pthreads managed by the OS kernel.

// Create the argument for KLT which contains the index of module and log streams for both of them
struct KltArgument {
    int module;
    ostringstream* stream;
};

void* kltEntry(void* rawArgument) {
    auto* argument = static_cast<KltArgument*>(rawArgument);
    runModule(argument->module, *argument->stream);
    return nullptr;
}

RunResult runKernelLevelThreads() {
    array<ostringstream, 2> streams;
    array<pthread_t, 2> threads;
    array<KltArgument, 2> arguments = {{{0, &streams[0]}, {1, &streams[1]}}};

    const auto start = Clock::now();
    int created = 0;
    // Create TWO KLTs
    for (int i = 0; i < 2; ++i) {
        const int error = pthread_create(&threads[i], nullptr, kltEntry, &arguments[i]);
        if (error != 0) {
            for (int j = 0; j < created; ++j) {
                pthread_join(threads[j], nullptr);
            }
            throw runtime_error(string("pthread_create failed: ") +
                                strerror(error));
        }
        ++created;
    }
    for (pthread_t thread : threads) {
        pthread_join(thread, nullptr);
    }

    const auto end = Clock::now();
    return {
        chrono::duration<double, milli>(end - start).count(), // Compute the duration executing the 2.3 environment
        {streams[0].str(), streams[1].str()}
    };
}

void printRun(const string& title, const RunResult& result) {
    cout << "\n========== " << title << " ==========\n";
    cout << "\n--- Module/thread 1 ---\n" << result.logs[0];
    cout << "\n--- Module/thread 2 ---\n" << result.logs[1];
    cout << fixed << setprecision(2)
         << "\nElapsed time: " << result.milliseconds << " ms\n";
}

void runComparison() {
    cout << "\nEach simulated CPU unit includes a " << TICK_DELAY.count()
         << " ms delay so timing differences are visible.\n";

    const RunResult single = runSingleThreaded();
    const RunResult ult = runUserLevelThreads();
    const RunResult klt = runKernelLevelThreads();

    printRun("SINGLE-THREADED (sequential)", single);
    printRun("TWO ULTs (cooperative, one KLT)", ult);
    printRun("TWO KLTs (POSIX pthread)", klt);

    cout << "\n========== TIME COMPARISON ==========\n";
    cout << left << setw(36) << "Environment" << right << setw(12)
         << "Time (ms)" << '\n';
    cout << string(48, '-') << '\n';
    cout << left << setw(36) << "Single-threaded" << right << setw(12)
         << single.milliseconds << '\n';
    cout << left << setw(36) << "Two ULTs / one kernel thread" << right
         << setw(12) << ult.milliseconds << '\n';
    cout << left << setw(36) << "Two POSIX KLTs" << right << setw(12)
         << klt.milliseconds << '\n';
    // Note: ULTs interleave but cannot execute in parallel. POSIX KLTs can overlap on the OS scheduler.
}

int main(int argc, char* argv[]) {

    // Used to run the comparison part without choosing the Menu Section
    // Using this PowerShell line: .\simulator.exe --compare
    if (argc == 2 && string(argv[1]) == "--compare") {
        runComparison();
        return 0;
    }

    int choice = 0;
    do {
        cout << "\n========== OS SIMULATOR ==========\n"
             << "1. Round Robin Scheduling\n"
             << "2. Priority Scheduling\n"
             << "3. Run and compare single-threaded, ULT, KLT\n"
             << "4. Exit\n"
             << "Enter your choice: ";

        if (!(cin >> choice)) {
            cerr << "Invalid input!\n";
            return 1;
        }

        if (choice == 1) {
            RoundRobin::run(createProcesses(), QUANTUM);
        } else if (choice == 2) {
            PriorityScheduling::run(createProcesses());
        } else if (choice == 3) {
            runComparison();
        } else if (choice != 4) {
            cout << "Invalid choice!\n";
        }
    } while (choice != 4);

    cout << "Exiting OS Simulator...\n";
    return 0;
}
