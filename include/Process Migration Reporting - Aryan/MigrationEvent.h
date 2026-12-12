#pragma once

#include <chrono>
#include "Process Migration Engine - Humza/MigrationResult.h"

using namespace std;

// A timestamped copy of a completed migration result.
struct MigrationEvent {
    MigrationResult result;
    chrono::system_clock::time_point timestamp;

    explicit MigrationEvent(const MigrationResult& migrationResult)
        : result(migrationResult), timestamp(chrono::system_clock::now()) {}
};

inline const char* migrationStatusToString(MigrationStatus status) noexcept {
    switch (status) {
        case MigrationStatus::Success: return "SUCCESS";
        case MigrationStatus::ProcessNotFound: return "PROCESS NOT FOUND";
        case MigrationStatus::InvalidDestination: return "INVALID DESTINATION";
        case MigrationStatus::InsufficientMemory: return "INSUFFICIENT MEMORY";
        case MigrationStatus::InsufficientCPU: return "INSUFFICIENT CPU";
        case MigrationStatus::DestinationFull: return "DESTINATION FULL";
        case MigrationStatus::AlreadyMigrating: return "ALREADY MIGRATING";
        case MigrationStatus::MigrationFailed: return "MIGRATION FAILED";
    }
    return "UNKNOWN STATUS";
}
