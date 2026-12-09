
#pragma once

#include <string>

enum class MigrationStatus {
    Success,
    ProcessNotFound,
    InvalidDestination,
    InsufficientMemory,
    InsufficientCPU,
    DestinationFull,
    AlreadyMigrating,
    MigrationFailed
};

struct MigrationResult {
    MigrationStatus status;
    int pid;
    int sourceMachineId;
    int destinationMachineId;
    std::string message;
};
