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

bool ProcessManager::machineCanAcceptNoLock(Machine *m, double cpu, int memMB) const {
    if (m == NULL) return false;
    if (m->cpuLoadNoLock() + cpu > 100.0) return false;
    if (m->memUsedNoLock() + memMB > m->memCapacityMB) return false;
    if (m->freeSlot() == -1) return false;
    return true;
}

bool ProcessManager::placeOnMachineNoLock(Machine *m, int pid, double cpu, int memMB) {
    int slot = m->freeSlot();
    if (slot == -1) return false;
    try {
        m->procs[slot].init(pid, cpu, memMB);
    } catch (const std::bad_alloc&) {
        return false;
    }
    m->used[slot] = true;
    return true;
}

int ProcessManager::tryPlaceFromWaitingNoLock(Machine *m) {
    lock_guard<mutex> wlock(waitingMtx);
    for (auto it = waitingQueue.begin(); it != waitingQueue.end(); ++it) {
        if (!machineCanAcceptNoLock(m, it->cpu, it->memMB))
            continue;
        if (!placeOnMachineNoLock(m, it->pid, it->cpu, it->memMB))
            continue;
        int assignedPid = it->pid;
        waitingQueue.erase(it);
        return assignedPid;
    }
    return -1;
}

ProcessCreationResult ProcessManager::createProcess(int machineId, double cpu, int memMB) {
    Machine *preferred = machines.getMachine(machineId);
    if (preferred == NULL || !std::isfinite(cpu) || cpu < 0 || cpu > 100 || memMB <= 0)
        return {ProcessCreationStatus::InvalidInput, -1, 0.0, -1};

    int pid;
    {
        lock_guard<mutex> pl(pidMtx);
        pid = nextPid++;
    }

    // Prefer the requested machine; otherwise any machine that stays <= 100% CPU.
    AllMachinesLock guard(machines, true);

    if (machineCanAcceptNoLock(preferred, cpu, memMB)) {
        const double existingCpuLoad = preferred->cpuLoadNoLock();
        if (!placeOnMachineNoLock(preferred, pid, cpu, memMB))
            return {ProcessCreationStatus::AllocationFailed, -1, existingCpuLoad, -1};
        return {ProcessCreationStatus::Created, pid, existingCpuLoad, preferred->id};
    }

    for (int i = 1; i <= machines.count(); i++) {
        if (i == machineId) continue;
        Machine *m = machines.getMachine(i);
        if (!machineCanAcceptNoLock(m, cpu, memMB)) continue;
        const double existingCpuLoad = m->cpuLoadNoLock();
        if (!placeOnMachineNoLock(m, pid, cpu, memMB))
            return {ProcessCreationStatus::AllocationFailed, -1, existingCpuLoad, -1};
        return {ProcessCreationStatus::Created, pid, existingCpuLoad, m->id};
    }

    // Every machine would exceed the CPU threshold or is out of capacity — wait.
    {
        lock_guard<mutex> wlock(waitingMtx);
        waitingQueue.push_back({pid, cpu, memMB});
    }
    return {ProcessCreationStatus::Queued, pid, preferred->cpuLoadNoLock(), -1};
}

ProcessDeletionResult ProcessManager::deleteProcess(int pid) {
    AllMachinesLock guard(machines, true);
    for (int i = 1; i <= machines.count(); i++) {
        Machine *m = machines.getMachine(i);
        int slot = m->findSlot(pid);
        if (slot == -1) continue;
        if (m->procs[slot].migrating)
            return {ProcessDeletionStatus::Migrating, -1, -1};

        m->procs[slot].clear();
        m->used[slot] = false;

        int assignedPid = tryPlaceFromWaitingNoLock(m);
        return {
            ProcessDeletionStatus::Deleted,
            assignedPid,
            assignedPid == -1 ? -1 : m->id
        };
    }
    return {ProcessDeletionStatus::NotFound, -1, -1};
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
    return s;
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

void ProcessManager::viewWaitingQueue() {
    lock_guard<mutex> wlock(waitingMtx);
    cout << "\n--- Waiting Queue ---\n";
    if (waitingQueue.empty()) {
        cout << "(empty)\n";
        return;
    }
    cout << left << setw(8) << "PID" << setw(8) << "CPU %"
         << setw(10) << "Mem MB" << "Status\n";
    for (const WaitingProcess &wp : waitingQueue) {
        cout << left << setw(8) << wp.pid << setw(8) << wp.cpu
             << setw(10) << wp.memMB << "Waiting\n";
    }
}

int ProcessManager::waitingCount() {
    lock_guard<mutex> wlock(waitingMtx);
    return static_cast<int>(waitingQueue.size());
}

void ProcessManager::viewAll() {
    for (int i = 1; i <= machines.count(); i++) viewProcesses(i);
    viewWaitingQueue();
}
