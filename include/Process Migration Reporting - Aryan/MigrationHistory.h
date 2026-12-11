#pragma once

#include <cstddef>
#include <mutex>
#include <vector>
#include "Process Migration Reporting - Aryan/MigrationEvent.h"

struct MigrationSummary {
    std::size_t total = 0;
    std::size_t successful = 0;
    std::size_t failed = 0;
};

class MigrationHistory {
private:
    std::vector<MigrationEvent> events;
    mutable std::mutex historyMutex;

public:
    void addEvent(const MigrationEvent& event);
    std::vector<MigrationEvent> getEvents() const;
    MigrationSummary getSummary() const;
};
