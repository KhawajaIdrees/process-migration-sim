
#pragma once

#include <thread>
#include <atomic>
#include <condition_variable>
#include <mutex>

#include "Process Load Simulator - Idrees/ProcessManager.h"

using namespace std;

class Scheduler {

private:

    MachineManager& machines;
    atomic<double> threshold;
    atomic<bool> running;
    mutex waitMutex;
    condition_variable waitCondition;
    thread schedulerThread;
    mutex recommendationMutex;
    bool recommendationPending;
    int recommendedPID;
    int recommendedSource;
    int recommendedDestination;
    double recommendedLoad;

    int lastPID;

    int lastDestination;

    void run();

public:

    Scheduler(MachineManager& mm, double limit = 80.0);

    ~Scheduler();

    void start();

    void stop();
    bool showRecommendationIfDue();

    void setThreshold(double limit);

    void scheduleOnce();

    bool manualMigration(int pid, int destinationId);
};
