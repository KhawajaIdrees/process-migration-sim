#pragma once
#include <string>
using namespace std;

const int PAGE_SIZE_KB = 4;   // simulated page size

enum ProcState { RUNNING, SUSPENDED, RESUMED, TERMINATED };
string stateToString(ProcState s);

// PCB: Process Control Block
class Process {
public:
    int pid;
    double cpu;               // CPU %
    int memMB;                // memory in MB
    ProcState state;
    bool migrating;           // true while a migration is moving this process

    int numPages;             // simulated memory image
    int* version;             // version number of each page
    bool* dirty;              // dirty bit of each page (used by pre-copy)

    Process();
    ~Process();
    Process(const Process&) = delete;              // no copying (pages are owned)
    Process& operator=(const Process&) = delete;

    void init(int pid, double cpu, int memMB);     // fill in the process and allocate pages
    void clear();                                  // free the pages
    double score(int memCapacityMB);               // CPU + memory score (higher = heavier)
};