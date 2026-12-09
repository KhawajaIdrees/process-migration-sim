
#pragma once

#include "Process Load Simulator - Idrees/MachineManager.h"
#include "Process Migration Engine - Humza/MigrationRequest.h"
#include "Process Migration Engine - Humza/MigrationResult.h"

class MigrationManager {
private:
    MachineManager& machines;

public:
    MigrationManager(MachineManager& mm);

    MigrationResult migrate(const MigrationRequest& request);
};
