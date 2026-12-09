#include "Process Load Simulator - Idrees/Process.h"

#include <memory>

string stateToString(ProcState s) {
    switch (s) {
        case RUNNING:    return "Running";
        case SUSPENDED:  return "Suspended";
        case RESUMED:    return "Resumed";
        case TERMINATED: return "Terminated";
        default:         return "Unknown";
    }
}

Process::Process() {
    pid = 0; cpu = 0; memMB = 0;
    state = RUNNING;
    migrating = false;
    numPages = 0;
    version = NULL;
    dirty = NULL;
}

Process::~Process() {
    clear();
}

void Process::init(int p, double c, int m) {
    if (m <= 0)
        m = 1;

    int pages = m * 1024 / PAGE_SIZE_KB;

    // Allocate both arrays safely before changing the existing object.
    std::unique_ptr<int[]> newVersion(new int[pages]);
    std::unique_ptr<bool[]> newDirty(new bool[pages]);

    for (int i = 0; i < pages; i++) {
        newVersion[i] = 0;
        newDirty[i] = false;
    }

    // Both allocations succeeded. Now replace the old data.
    clear();

    pid = p;
    cpu = c;
    memMB = m;
    state = RUNNING;
    migrating = false;
    numPages = pages;

    version = newVersion.release();
    dirty = newDirty.release();
}

void Process::clear() {
    delete[] version;
    delete[] dirty;
    version = nullptr;
    dirty = nullptr;
    numPages = 0;
    pid = 0;
    cpu = 0;
    memMB = 0;
    state = TERMINATED;
    migrating = false;
}

double Process::score(int memCapacityMB) {
    if (memCapacityMB <= 0) return cpu;      // fall back to CPU-only score
    return cpu + 100.0 * memMB / memCapacityMB;
}