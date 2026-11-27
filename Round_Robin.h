#ifndef ROUND_ROBIN_H
#define ROUND_ROBIN_H

#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <limits>
#include <functional>
#include <ostream>
#include "SimulatedProcess.h"

using namespace std;

class RoundRobin {
public:
    static void run(
        vector<SimulatedProcess> processes,
        int quantum,
        ostream& out = cout,
        const function<void()>& onCpuTick = [] {} // This is a Callback Function
    ) {

        if (quantum <= 0) {
            out << "Invalid time quantum\n";
            return;
        }

        // This version assumes all processes arrive at time 0.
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

        queue<int> readyQueue;
        int currentTime = 0;
        int completed = 0;

        // NEW -> READY (with ONLY arrivalTime = 0)
        /*
        for (size_t i = 0; i < processes.size(); i++) {
            SimulatedProcess& p = processes[i];
            p.state = ProcessState::READY;
            readyQueue.push(static_cast<int>(i));
            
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

                        readyQueue.push(static_cast<int>(i));

                        out << "Time " << currentTime
                            << ": P" << p.pid
                            << " NEW -> READY\n";
                    }
            }
        };

        // Check whether any blocked I/O has completed.
        auto checkIO = [&]() {
            for (size_t i = 0; i < processes.size(); i++) {
                SimulatedProcess& p = processes[i];

                if (p.state == ProcessState::BLOCKED &&
                    currentTime >= p.unblockTime) {

                    p.state = ProcessState::READY;
                    readyQueue.push(static_cast<int>(i));

                    out << "Time " << currentTime
                         << ": P" << p.pid
                         << " BLOCKED -> READY (I/O completed)\n";
                }
            }
        };

        while (completed < static_cast<int>(processes.size())) {

            checkArrivals();
            checkIO();

            // If no process is ready, CPU becomes idle.
            if (readyQueue.empty()) {
                // Define nextEvent as the end time of the whole execution
                int nextEvent = numeric_limits<int>::max();

                for (const SimulatedProcess& p : processes) {
                    if (p.state == ProcessState::NEW) {
                        nextEvent = min(nextEvent, p.arrivalTime);
                    }
                    // If there are any BLOCKED processes
                    else if (p.state == ProcessState::BLOCKED) {
                        // Change the value of nextEvent to the unblockTime of the BLOCKED process
                        nextEvent = min(nextEvent, p.unblockTime);
                    }
                }

                // No BLOCKED process exists
                if (nextEvent == numeric_limits<int>::max()) {
                    out << "No runnable process or pending I/O\n";
                    break;
                }

                out << "CPU IDLE from " << currentTime
                     << " to " << nextEvent << "\n";

                currentTime = nextEvent;

                continue;
            }

            // Dispatch next ready process.
            int index = readyQueue.front();
            readyQueue.pop();

            SimulatedProcess& p = processes[index];
            p.state = ProcessState::RUNNING;

            out << "\nTime " << currentTime
                 << ": P" << p.pid
                 << " READY -> RUNNING\n";

            int usedQuantum = 0;

            // Execute one simulated CPU unit at a time.
            while (usedQuantum < quantum) {

                currentTime++;
                usedQuantum++;
                p.cpuExecuted++;
                p.remainingTime--;

                onCpuTick();

                // Check new arrival process with arrivalTime
                checkArrivals();
                // Other I/O operations may complete in parallel.
                checkIO();

                if (p.remainingTime == 0) {
                    p.state = ProcessState::TERMINATED;
                    completed++;

                    out << "Time " << currentTime
                         << ": P" << p.pid
                         << " RUNNING -> TERMINATED\n";
                    break;
                }

                // Has the process reached its I/O request?
                if (!p.ioRequested &&
                    p.ioRequestAt >= 0 &&
                    p.cpuExecuted == p.ioRequestAt) {

                    p.ioRequested = true;
                    p.state = ProcessState::BLOCKED;
                    p.unblockTime = currentTime + p.ioDuration;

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
                 << " executed for " << usedQuantum
                 << " units\n";

            // Quantum expired, but process is not blocked or done.
            if (p.state == ProcessState::RUNNING) {
                p.state = ProcessState::READY;
                readyQueue.push(index);

                out << "Time " << currentTime
                     << ": P" << p.pid
                     << " RUNNING -> READY\n";
            }

            out << "-------------------\n";
        }
    }
};

#endif
