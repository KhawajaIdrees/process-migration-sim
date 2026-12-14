#include "Process Load Simulator - Idrees/ProcessManager.h"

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
} // namespace

int main() {
    MachineManager machines;
    machines.addMachine("Machine-1", 1024);
    machines.addMachine("Machine-2", 1024);
    ProcessManager processes(machines);

    // Fill both machines to the 100% CPU limit.
    require(processes.createProcess(1, 60.0, 100).status == ProcessCreationStatus::Created,
            "first process on machine 1");
    require(processes.createProcess(1, 40.0, 100).status == ProcessCreationStatus::Created,
            "second process fills machine 1 CPU");
    require(processes.createProcess(2, 70.0, 100).status == ProcessCreationStatus::Created,
            "first process on machine 2");
    require(processes.createProcess(2, 30.0, 100).status == ProcessCreationStatus::Created,
            "second process fills machine 2 CPU");

    // Next process cannot fit without exceeding 100% CPU on any machine.
    const ProcessCreationResult queued = processes.createProcess(1, 25.0, 50);
    require(queued.status == ProcessCreationStatus::Queued,
            "process should wait when all machines are at CPU capacity");
    require(queued.pid > 0, "queued process should receive a PID");
    require(processes.waitingCount() == 1, "waiting queue should hold one process");
    require(!processes.findProcess(queued.pid).found,
            "queued process should not be running on a machine yet");

    // Prefer another machine when the requested one is full but another has room.
    MachineManager machines2;
    machines2.addMachine("Machine-1", 1024);
    machines2.addMachine("Machine-2", 1024);
    ProcessManager processes2(machines2);
    require(processes2.createProcess(1, 100.0, 100).status == ProcessCreationStatus::Created,
            "fill preferred machine");
    const ProcessCreationResult alternate = processes2.createProcess(1, 20.0, 50);
    require(alternate.status == ProcessCreationStatus::Created,
            "should place on another machine that has CPU room");
    require(alternate.machineId == 2, "alternate placement should use machine 2");

    // Completing a process frees CPU and admits the waiting process onto that machine.
    // Delete the 40% process on machine 1 (PID 101) so 25% waiting fits.
    const ProcessDeletionResult deleted = processes.deleteProcess(101);
    require(deleted.status == ProcessDeletionStatus::Deleted, "delete should succeed");
    require(deleted.assignedPid == queued.pid,
            "waiting process should start when a machine frees CPU");
    require(deleted.assignedMachineId == 1,
            "waiting process should land on the machine that freed capacity");
    require(processes.waitingCount() == 0, "waiting queue should be empty after admission");

    const ProcSnapshot running = processes.findProcess(queued.pid);
    require(running.found, "admitted process should be findable");
    require(running.machineId == 1, "admitted process should run on machine 1");
    require(running.cpu == 25.0, "admitted process should keep its CPU request");

    // CPU on machine 1 after delete+admit: 60 + 25 = 85, never above 100.
    require(machines.getMachine(1)->getCpuLoad() <= 100.0,
            "machine CPU must stay at or below the 100% threshold");

    std::cout << "All waiting queue tests passed.\n";
    return 0;
}
