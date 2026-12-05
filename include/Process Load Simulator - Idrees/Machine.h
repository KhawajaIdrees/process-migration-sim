#pragma once
#include <mutex>
#include <string>
#include "Process Load Simulator - Idrees/Process.h"
using namespace std;

const int MAX_PROCS = 30;     // process slots per machine

class Machine {
public:
    int id;                   // lock order: lower ID is locked first
    string name;
    int memCapacityMB;
    mutex mtx;                // protects the process table below
    Process procs[MAX_PROCS]; // process table
    bool used[MAX_PROCS];     // true if the slot holds a process

    Machine(int id, string name, int memCapacityMB);

    // These do NOT lock. The caller must already hold mtx.
    int findSlot(int pid);        // slot index of a PID, or -1
    int freeSlot();               // first free slot, or -1
    int countNoLock();
    double cpuLoadNoLock();
    int memUsedNoLock();
    double memoryLoadNoLock();
    double totalLoadNoLock();

    // These lock the mutex themselves
    double getCpuLoad();
    int getMemUsed();
};