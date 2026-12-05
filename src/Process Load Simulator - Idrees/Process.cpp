#include "Process Load Simulator - Idrees/Process.h"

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
    clear();
    if (m <= 0) m = 1;                       // safety: never allocate 0 or negative pages
    pid = p; cpu = c; memMB = m;
    state = RUNNING;
    migrating = false;
    numPages = m * 1024 / PAGE_SIZE_KB;      // e.g. 120 MB = 30720 pages
    version = new int[numPages];
    dirty = new bool[numPages];
    for (int i = 0; i < numPages; i++) {
        version[i] = 0;
        dirty[i] = false;
    }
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