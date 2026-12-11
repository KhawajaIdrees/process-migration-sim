#include "Process Migration Reporting - Aryan/MigrationHistory.h"

void MigrationHistory::addEvent(const MigrationEvent& event) {
    std::lock_guard<std::mutex> lock(historyMutex);
    events.push_back(event);
}

std::vector<MigrationEvent> MigrationHistory::getEvents() const {
    std::lock_guard<std::mutex> lock(historyMutex);
    return events;
}

MigrationSummary MigrationHistory::getSummary() const {
    std::lock_guard<std::mutex> lock(historyMutex);
    MigrationSummary summary;
    summary.total = events.size();
    for (const MigrationEvent& event : events) {
        if (event.result.status == MigrationStatus::Success)
            ++summary.successful;
        else
            ++summary.failed;
    }
    return summary;
}
