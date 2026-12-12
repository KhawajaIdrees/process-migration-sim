#include "Process Migration Reporting - Aryan/MigrationHistory.h"

using namespace std;

void MigrationHistory::addEvent(const MigrationEvent& event) {
    lock_guard<mutex> lock(historyMutex);
    events.push_back(event);
}

vector<MigrationEvent> MigrationHistory::getEvents() const {
    lock_guard<mutex> lock(historyMutex);
    return events;
}

MigrationSummary MigrationHistory::getSummary() const {
    lock_guard<mutex> lock(historyMutex);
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
