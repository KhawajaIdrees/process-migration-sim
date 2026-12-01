#include "Machine.h"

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

// Real CPU load, NOT capped. The scheduler uses this to decide overload.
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

double Machine::getCpuLoad() {
    lock_guard<mutex> lock(mtx);
    return cpuLoadNoLock();
}

int Machine::getMemUsed() {
    lock_guard<mutex> lock(mtx);
    return memUsedNoLock();
}