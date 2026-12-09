#pragma once

struct MigrationRequest {
    int pid;
    int sourceMachineId;
    int destinationMachineId;
};