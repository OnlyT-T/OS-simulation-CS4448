#ifndef SIMULATEDPROCESS_H
#define SIMULATEDPROCESS_H

#include <string>

enum class ProcessState {
    NEW,
    READY,
    RUNNING,
    BLOCKED,
    TERMINATED
};

class SimulatedProcess {
public:
    int pid;
    int arrivalTime;
    int burstTime;
    int remainingTime;
    int priority;
    ProcessState state;

    // I/O simulation attributes
    int cpuExecuted;
    int ioRequestAt;
    int ioDuration;
    bool ioRequested;
    int unblockTime;

    SimulatedProcess(int id, int arrival, int burst, int pri)
        : pid(id),
          arrivalTime(arrival),
          burstTime(burst),
          remainingTime(burst),
          priority(pri),
          state(ProcessState::NEW),
          cpuExecuted(0),
          ioRequestAt(-1),
          ioDuration(0),
          ioRequested(false),
          unblockTime(-1) {}

    std::string getState() const {
        switch (state) {
            case ProcessState::NEW:
                return "NEW";
            case ProcessState::READY:
                return "READY";
            case ProcessState::RUNNING:
                return "RUNNING";
            case ProcessState::BLOCKED:
                return "BLOCKED";
            case ProcessState::TERMINATED:
                return "TERMINATED";
        }

        return "UNKNOWN";
    }
};

#endif