#pragma once

#include <cstddef>
#include <mutex>
#include <vector>
#include "Process Migration Reporting - Aryan/MigrationEvent.h"

using namespace std;

struct MigrationSummary {
    size_t total = 0;
    size_t successful = 0;
    size_t failed = 0;
};

class MigrationHistory {
private:
    vector<MigrationEvent> events;
    mutable mutex historyMutex;

public:
    void addEvent(const MigrationEvent& event);
    vector<MigrationEvent> getEvents() const;
    MigrationSummary getSummary() const;
};
