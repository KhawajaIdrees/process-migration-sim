#pragma once
#include <mutex>
#include <string>
#include "Process Load Simulator - Idrees/MachineManager.h"
using namespace std;

// A safe copy of a process's fields. Never hands out a live pointer.
struct ProcSnapshot {
    int pid;
    double cpu;
    int memMB;
    ProcState state;
    bool migrating;
    int machineId;
    int slot;
    bool found;
};

enum class ProcessCreationStatus {
    Created,
    InvalidInput,
    CpuLimitExceeded,
    CapacityExceeded,
    AllocationFailed
};

struct ProcessCreationResult {
    ProcessCreationStatus status;
    int pid;
    double existingCpuLoad;
};

// Locks all machines in ID order and releases them automatically (RAII).
class AllMachinesLock {
public:
    AllMachinesLock(MachineManager &mm, bool doLock) : m(mm), locked(doLock) {
        if (locked)
            for (int i = 1; i <= m.count(); i++)
                m.getMachine(i)->mtx.lock();
    }
    ~AllMachinesLock() {
        if (locked)
            for (int i = m.count(); i >= 1; i--)
                m.getMachine(i)->mtx.unlock();
    }
private:
    MachineManager &m;
    bool locked;
    AllMachinesLock(const AllMachinesLock&) = delete;
    AllMachinesLock& operator=(const AllMachinesLock&) = delete;
};

class ProcessManager {
public:
    ProcessManager(MachineManager &mm) : machines(mm) { nextPid = 100; }

    ProcessCreationResult createProcess(int machineId, double cpu, int memMB);
    int deleteProcess(int pid);                                // 1 deleted, 0 not found, -1 migrating
    void viewProcesses(int machineId);
    void viewAll();

    // Safe lookup: returns a COPY of the fields, never a live pointer.
    ProcSnapshot findProcess(int pid);

    // For MigrationManager: set/clear the migrating flag under lock.
    int setMigrating(int pid, bool flag);                      // 1 ok, 0 not found

private:
    MachineManager &machines;
    int nextPid;
    mutex pidMtx;
    void lockAll();
    void unlockAll();
};