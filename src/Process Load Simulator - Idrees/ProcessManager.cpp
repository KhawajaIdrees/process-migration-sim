#include "Process Load Simulator - Idrees/ProcessManager.h"
#include <new>
#include <iostream>
#include <iomanip>
#include <mutex>
#include <string>
#include <cmath>
using namespace std;

void ProcessManager::lockAll() {
    for (int i = 1; i <= machines.count(); i++)
        machines.getMachine(i)->mtx.lock();
}

void ProcessManager::unlockAll() {
    for (int i = machines.count(); i >= 1; i--)
        machines.getMachine(i)->mtx.unlock();
}

ProcessCreationResult ProcessManager::createProcess(int machineId, double cpu, int memMB) {
    Machine *m = machines.getMachine(machineId);
    if (m == NULL || !std::isfinite(cpu) || cpu < 0 || cpu > 100 || memMB <= 0)
        return {ProcessCreationStatus::InvalidInput, -1, 0.0};

    lock_guard<mutex> lock(m->mtx);
    const double existingCpuLoad = m->cpuLoadNoLock();
    if (existingCpuLoad + cpu > 100.0)
        return {ProcessCreationStatus::CpuLimitExceeded, -1, existingCpuLoad};
    if (m->memUsedNoLock() + memMB > m->memCapacityMB)
        return {ProcessCreationStatus::CapacityExceeded, -1, existingCpuLoad};
    int slot = m->freeSlot();
    if (slot == -1)
        return {ProcessCreationStatus::CapacityExceeded, -1, existingCpuLoad};

    int pid;
    {
        lock_guard<mutex> pl(pidMtx);
        pid = nextPid++;
    }
    try {
        m->procs[slot].init(pid, cpu, memMB);
    } catch (const std::bad_alloc&) {
        return {ProcessCreationStatus::AllocationFailed, -1, existingCpuLoad};
    }

    m->used[slot] = true;
    return {ProcessCreationStatus::Created, pid, existingCpuLoad};
}

// RAII lock: no way to leak a lock on an early return.
int ProcessManager::deleteProcess(int pid) {
    AllMachinesLock guard(machines, true);
    for (int i = 1; i <= machines.count(); i++) {
        Machine *m = machines.getMachine(i);
        int slot = m->findSlot(pid);
        if (slot == -1) continue;
        if (m->procs[slot].migrating) return -1;
        m->procs[slot].clear();
        m->used[slot] = false;
        return 1;
    }
    return 0;
}

ProcSnapshot ProcessManager::findProcess(int pid) {
    ProcSnapshot s;
    s.pid = 0; s.cpu = 0; s.memMB = 0;
    s.state = RUNNING; s.migrating = false;
    s.machineId = 0; s.slot = -1; s.found = false;

    AllMachinesLock guard(machines, true);
    for (int i = 1; i <= machines.count(); i++) {
        Machine *m = machines.getMachine(i);
        int slot = m->findSlot(pid);
        if (slot != -1) {
            Process &p = m->procs[slot];
            s.pid = p.pid; s.cpu = p.cpu; s.memMB = p.memMB;
            s.state = p.state; s.migrating = p.migrating;
            s.machineId = m->id; s.slot = slot; s.found = true;
            break;
        }
    }
    return s;   // guard unlocks here
}

int ProcessManager::setMigrating(int pid, bool flag) {
    AllMachinesLock guard(machines, true);
    for (int i = 1; i <= machines.count(); i++) {
        Machine *m = machines.getMachine(i);
        int slot = m->findSlot(pid);
        if (slot != -1) { m->procs[slot].migrating = flag; return 1; }
    }
    return 0;
}

void ProcessManager::viewProcesses(int machineId) {
    Machine *m = machines.getMachine(machineId);
    if (m == NULL) { cout << "Invalid machine ID.\n"; return; }

    lock_guard<mutex> lock(m->mtx);
    cout << "\n--- " << m->name << " ---\n";
    cout << fixed << setprecision(1)
         << "CPU load: " << m->cpuLoadNoLock() << "%, "
         << "Memory load: " << m->memoryLoadNoLock() << "%, "
         << "Total load: " << m->totalLoadNoLock() << "%\n";
    if (m->countNoLock() == 0) { cout << "(no processes)\n"; return; }
    cout << left << setw(8) << "PID" << setw(8) << "CPU %"
         << setw(10) << "Mem MB" << "Status\n";
    for (int i = 0; i < MAX_PROCS; i++) {
        if (!m->used[i]) continue;
        Process &p = m->procs[i];
        cout << left << setw(8) << p.pid << setw(8) << p.cpu
             << setw(10) << p.memMB << stateToString(p.state)
             << (p.migrating ? " (migrating)" : "") << "\n";
    }
}

void ProcessManager::viewAll() {
    for (int i = 1; i <= machines.count(); i++) viewProcesses(i);
}