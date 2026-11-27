#ifndef PRIORITY_SCHEDULING_H
#define PRIORITY_SCHEDULING_H

#include <iostream>
#include <vector>
#include <limits>
#include <functional>
#include <algorithm>
#include "SimulatedProcess.h"

using namespace std;

class PriorityScheduling {
public:
    static void run(
        vector<SimulatedProcess> processes,
        ostream& out = cout,
        const function<void()>& onCpuTick = [] {} // Also Callback Function
    ) {

        int currentTime = 0;
        int completed = 0;

        // Validate input
        for (const SimulatedProcess& p : processes) {
            if (p.arrivalTime < 0 ||
                p.burstTime <= 0 ||
                p.ioDuration < 0 ||
                (p.ioRequestAt >= 0 &&
                 (p.ioRequestAt <= 0 ||
                  p.ioRequestAt >= p.burstTime ||
                  p.ioDuration == 0))) {

                out << "Invalid process input\n";
                return;
            }
        }

        // NEW -> READY (with ONLY arrivalTime = 0)
        /*
        for (SimulatedProcess& p : processes) {
            p.state = ProcessState::READY;

            out << "Time " << currentTime
                 << ": P" << p.pid
                 << " NEW -> READY\n";
        }
        */

        // NEW -> READY (with dynamic arrivalTime)
        auto checkArrivals = [&]() {
            for (size_t i = 0; i < processes.size(); i++) {
                SimulatedProcess& p = processes[i];

                if (p.state == ProcessState::NEW &&
                    p.arrivalTime <= currentTime) {
                        p.state = ProcessState::READY;

                        out << "Time " << currentTime
                            << ": p" << p.pid
                            << " NEW -> READY\n";
                    }
            }
        };

        // Check whether I/O has completed
        auto checkIO = [&]() {

            for (SimulatedProcess& p : processes) {

                if (p.state == ProcessState::BLOCKED &&
                    currentTime >= p.unblockTime) {

                    p.state = ProcessState::READY;

                    out << "Time " << currentTime
                         << ": P" << p.pid
                         << " BLOCKED -> READY (I/O completed)\n";
                }
            }
        };

        // Continue until every process terminates
        while (completed < static_cast<int>(processes.size())) {

            checkArrivals();
            checkIO();

            // SCHEDULING
            // Find the READY process with highest priority
            int selected = -1;

            for (size_t i = 0; i < processes.size(); i++) {

                if (processes[i].state != ProcessState::READY) {
                    continue;
                }

                if (
                    selected == -1 ||
                    processes[i].priority < processes[selected].priority ||
                    (processes[i].priority == processes[selected].priority &&
                     processes[i].pid < processes[selected].pid)
                    ) {
                    selected = static_cast<int>(i);
                }
            }

            // No READY process: wait for I/O
            if (selected == -1) {

                int nextEvent = numeric_limits<int>::max();

                for (const SimulatedProcess& p : processes) {
                    if (p.state == ProcessState::NEW) {
                        nextEvent = min(nextEvent, p.arrivalTime);
                    }

                    else if (p.state == ProcessState::BLOCKED) {

                        nextEvent = p.unblockTime;
                    }
                }

                if (nextEvent == numeric_limits<int>::max()) {
                    out << "No runnable process or pending I/O\n";
                    break;
                }

                out << "CPU IDLE from " << currentTime
                     << " to " << nextEvent << "\n";

                currentTime = nextEvent;

                continue;
            }

            // DISPATCH selected process
            SimulatedProcess& p = processes[selected];
            p.state = ProcessState::RUNNING;

            out << "\nTime " << currentTime
                 << ": P" << p.pid
                 << " READY -> RUNNING\n";

            int executedThisTurn = 0;

            // Non-preemptive execution
            while (p.state == ProcessState::RUNNING) {

                currentTime++;
                executedThisTurn++;

                p.cpuExecuted++;
                p.remainingTime--;

                onCpuTick();

                checkArrivals();
                // I/O of other processes may complete
                checkIO();

                // Process finished
                if (p.remainingTime == 0) {

                    p.state = ProcessState::TERMINATED;
                    completed++;

                    out << "Time " << currentTime
                         << ": P" << p.pid
                         << " RUNNING -> TERMINATED\n";

                    break;
                }

                // Process requests I/O
                if (!p.ioRequested &&
                    p.ioRequestAt >= 0 &&
                    p.cpuExecuted == p.ioRequestAt) {

                    p.ioRequested = true;
                    p.state = ProcessState::BLOCKED;

                    p.unblockTime =
                        currentTime + p.ioDuration;

                    out << "Time " << currentTime
                         << ": P" << p.pid
                         << " RUNNING -> BLOCKED\n";

                    out << "P" << p.pid
                         << " I/O completion scheduled at Time "
                         << p.unblockTime << "\n";

                    break;
                }
            }

            out << "P" << p.pid
                 << " executed for "
                 << executedThisTurn << " units\n";

            out << "-------------------\n";
        }
    }
};

#endif
