#include "Process Load Simulator - Idrees/Machine.h"
#include <algorithm>

Machine::Machine(int i, string n, int cap) {
    id = i;
    name = n;
    memCapacityMB = cap;
    for (int k = 0; k < MAX_PROCS; k++) used[k] = false;
}

int Machine::findSlot(int pid) {
    for (int i = 0; i < MAX_PROCS; i++)
        if (used[i] && procs[i].pid == pid) return i;
    return -1;
}

int Machine::freeSlot() {
    for (int i = 0; i < MAX_PROCS; i++)
        if (!used[i]) return i;
    return -1;
}

int Machine::countNoLock() {
    int n = 0;
    for (int i = 0; i < MAX_PROCS; i++)
        if (used[i]) n++;
    return n;
}

// CPU load is the sum of process CPU percentages and is not capped.
double Machine::cpuLoadNoLock() {
    double sum = 0;
    for (int i = 0; i < MAX_PROCS; i++)
        if (used[i]) sum += procs[i].cpu;
    return sum;
}

int Machine::memUsedNoLock() {
    int sum = 0;
    for (int i = 0; i < MAX_PROCS; i++)
        if (used[i]) sum += procs[i].memMB;
    return sum;
}

double Machine::memoryLoadNoLock() {
    if (memCapacityMB <= 0) return 0;
    return 100.0 * memUsedNoLock() / memCapacityMB;
}

double Machine::totalLoadNoLock() {
    double cpu = cpuLoadNoLock();
    double memory = memoryLoadNoLock();
    double total = (0.5 * cpu) + (0.5 * memory);
    return min(100.0, total);
}

double Machine::getCpuLoad() {
    lock_guard<mutex> lock(mtx);
    return cpuLoadNoLock();
}

int Machine::getMemUsed() {
    lock_guard<mutex> lock(mtx);
    return memUsedNoLock();
}