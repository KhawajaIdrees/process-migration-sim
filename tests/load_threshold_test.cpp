#include "Process Load Simulator - Idrees/ProcessManager.h"
#include "Process Migration Engine - Humza/MigrationManager.h"
#include "Process Migration Engine - Humza/Synchronization.h"
#include "Process Migration Recommender - Nishaat/Monitor.h"
#include "Process Migration Recommender - Nishaat/Scheduler.h"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void require(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "TEST FAILED: " << message << '\n';
        std::exit(1);
    }
}

bool automaticMigrationOccurs(double cpu, int memoryMB, bool& overloaded) {
    MachineManager machines;
    machines.addMachine("Machine-1", 1024);
    machines.addMachine("Machine-2", 1024);

    ProcessManager processes(machines);
    const ProcessCreationResult created =
        processes.createProcess(1, cpu, memoryMB);
    require(created.status == ProcessCreationStatus::Created,
            "test process should be created");

    Monitor monitor(machines, 80.0);
    overloaded = monitor.isOverloaded(1);

    MigrationManager migrationManager(machines);
    Synchronization synchronization(migrationManager);
    Scheduler scheduler(machines, synchronization, 80.0);
    synchronization.start();
    scheduler.scheduleOnce();
    synchronization.stop();

    return processes.findProcess(created.pid).machineId == 2;
}
} // namespace

int main() {
    bool overloaded = true;
    const bool migratedAtCpu85 =
        automaticMigrationOccurs(85.0, 500, overloaded);
    require(!overloaded,
            "85% CPU with 48.8% memory should be normal at 66.9% total load");
    require(!migratedAtCpu85,
            "scheduler should not migrate when total load is below threshold");

    const bool migratedAboveTotalThreshold =
        automaticMigrationOccurs(70.0, 1024, overloaded);
    require(overloaded,
            "machine with 85% total load should be marked overloaded");
    require(migratedAboveTotalThreshold,
            "scheduler should migrate when total load exceeds threshold");

    std::cout << "All load threshold tests passed.\n";
    return 0;
}
