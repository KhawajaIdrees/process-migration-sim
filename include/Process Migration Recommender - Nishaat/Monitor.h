
#pragma once

#include <thread>
#include <atomic>
#include <condition_variable>
#include <mutex>

#include "Process Load Simulator - Idrees/MachineManager.h"

using namespace std;

class Monitor {
private:
    MachineManager& machines;

    atomic<double> threshold;
    atomic<bool> running;
    atomic<bool> displayPending;

    thread monitorThread;

    mutex waitMutex;
    condition_variable waitCondition;

    void run();

public:
    Monitor(MachineManager& mm, double limit = 80.0);
    ~Monitor();

    void start();
    void stop();

    void setThreshold(double limit);
    bool isOverloaded(int machineId);

    bool showIfDue();
};
