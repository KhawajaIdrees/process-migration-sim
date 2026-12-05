#include "Process Load Simulator - Idrees/MachineManager.h"
#include <iostream>
#include <iomanip>
using namespace std;

MachineManager::MachineManager() {
    machineCount = 0;
}

MachineManager::~MachineManager() {
    for (int i = 0; i < machineCount; i++) delete machines[i];
}

int MachineManager::addMachine(string name, int memCapacityMB) {
    if (machineCount >= MAX_MACHINES) return -1;
    int id = machineCount + 1;
    machines[machineCount] = new Machine(id, name, memCapacityMB);
    machineCount++;
    return id;
}

Machine* MachineManager::getMachine(int id) {
    if (id < 1 || id > machineCount) return NULL;
    return machines[id - 1];
}

int MachineManager::count() {
    return machineCount;
}

void MachineManager::showLoad() {
    cout << "\n--- Machine Load ---\n";
    cout << left << setw(5) << "ID" << setw(14) << "Name"
         << setw(14) << "CPU Load (%)" << setw(18) << "Memory (MB)"
         << setw(16) << "Memory Load (%)" << setw(16) << "Total Load (%)"
         << setw(10) << "Processes\n";
    for (int i = 0; i < machineCount; i++) {
        Machine *m = machines[i];
        lock_guard<mutex> lock(m->mtx);
        string mem = to_string(m->memUsedNoLock()) + "/" + to_string(m->memCapacityMB);
        cout << left << setw(5) << m->id << setw(14) << m->name
             << setw(14) << fixed << setprecision(1) << m->cpuLoadNoLock()
             << setw(18) << mem << setw(16) << m->memoryLoadNoLock()
             << setw(16) << m->totalLoadNoLock() << setw(10) << m->countNoLock() << "\n";
    }
}