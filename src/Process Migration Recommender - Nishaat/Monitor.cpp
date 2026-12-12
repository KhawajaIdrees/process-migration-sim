
#include "Process Migration Recommender - Nishaat/Monitor.h"

#include <iostream>
#include <iomanip>
#include <chrono>

using namespace std;

Monitor::Monitor(MachineManager& mm, double limit)
    : machines(mm), threshold(limit),
      running(false), displayPending(false) {
}

Monitor::~Monitor() {
    stop();
}

void Monitor::start() {
    if (running)
        return;

    running = true;
    monitorThread = thread(&Monitor::run, this);
}

void Monitor::stop() {
    running = false;
    waitCondition.notify_all();

    if (monitorThread.joinable())
        monitorThread.join();
}

void Monitor::setThreshold(double limit) {
    if (limit >= 0 && limit <= 100)
        threshold.store(limit);
}

bool Monitor::isOverloaded(int machineId) {
    Machine* m = machines.getMachine(machineId);

    if (m == NULL)
        return false;

    lock_guard<mutex> lock(m->mtx);

    return m->totalLoadNoLock() > threshold.load();
}

// Background thread: waits 10 seconds and marks monitoring as ready.
void Monitor::run() {
    while (running) {

        unique_lock<mutex> lock(waitMutex);

        if (waitCondition.wait_for(
            lock,
            chrono::seconds(10),
            [this] { return !running.load(); })) {
            break;
        }

        displayPending = true;
    }
}

// Main thread: prints monitoring when called from the menu.
bool Monitor::showIfDue() {

    if (!displayPending.exchange(false))
        return false;

    cout << "\n===== MACHINE MONITOR =====\n";

    for (int i = 1; i <= machines.count(); i++) {

        Machine* m = machines.getMachine(i);

        if (m == NULL)
            continue;

        lock_guard<mutex> lock(m->mtx);

        double cpu = m->cpuLoadNoLock();
        double memory = m->memoryLoadNoLock();
        double total = m->totalLoadNoLock();

        cout << fixed << setprecision(1);

        cout << m->name
             << " | CPU: " << cpu << "%"
             << " | Memory: " << memory << "%"
             << " | Total: " << total << "%";

        if (total > threshold.load())
            cout << " | OVERLOADED";
        else
            cout << " | NORMAL";

        cout << "\n";
    }

    cout << "===========================\n\n";

    return true;
}
