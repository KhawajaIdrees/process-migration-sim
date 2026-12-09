
#include "Process Migration Engine - Humza/MigrationManager.h"

#include <memory>
#include <vector>
#include <mutex>
#include <new>

using namespace std;

namespace {

MigrationResult makeResult(
    MigrationStatus status,
    int pid,
    int sourceId,
    int destinationId,
    const string& message
) {
    return {status, pid, sourceId, destinationId, message};
}

}

MigrationManager::MigrationManager(MachineManager& mm)
    : machines(mm) {
}

MigrationResult MigrationManager::migrate(const MigrationRequest& request) {

    int pid = request.pid;
    int sourceId = request.sourceMachineId;
    int destinationId = request.destinationMachineId;

    Machine* source = machines.getMachine(sourceId);
    Machine* destination = machines.getMachine(destinationId);

    if (source == nullptr) {
        return makeResult(
            MigrationStatus::ProcessNotFound,
            pid, sourceId, destinationId,
            "Invalid source machine."
        );
    }

    if (destination == nullptr || sourceId == destinationId) {
        return makeResult(
            MigrationStatus::InvalidDestination,
            pid, sourceId, destinationId,
            "Invalid destination machine."
        );
    }

    // Lock both machines in ascending ID order.
    Machine* first = sourceId < destinationId ? source : destination;
    Machine* second = sourceId < destinationId ? destination : source;

    unique_lock<mutex> firstLock(first->mtx);
    unique_lock<mutex> secondLock(second->mtx);

    // Find the original process.
    int sourceSlot = source->findSlot(pid);

    if (sourceSlot == -1) {
        return makeResult(
            MigrationStatus::ProcessNotFound,
            pid, sourceId, destinationId,
            "Process was not found on the source machine."
        );
    }

    Process& original = source->procs[sourceSlot];

    if (original.migrating) {
        return makeResult(
            MigrationStatus::AlreadyMigrating,
            pid, sourceId, destinationId,
            "Process is already migrating."
        );
    }

    if (original.state != RUNNING) {
        return makeResult(
            MigrationStatus::MigrationFailed,
            pid, sourceId, destinationId,
            "Process is not running."
        );
    }

    if (original.memMB <= 0 || original.numPages <= 0 ||
        original.version == nullptr || original.dirty == nullptr) {
        return makeResult(
            MigrationStatus::MigrationFailed,
            pid, sourceId, destinationId,
            "Process memory data is invalid."
        );
    }

    // Check destination process-table capacity.
    int destinationSlot = destination->freeSlot();

    if (destinationSlot == -1) {
        return makeResult(
            MigrationStatus::DestinationFull,
            pid, sourceId, destinationId,
            "Destination process table is full."
        );
    }

    // Check available memory.
    if (destination->memUsedNoLock() + original.memMB >
        destination->memCapacityMB) {
        return makeResult(
            MigrationStatus::InsufficientMemory,
            pid, sourceId, destinationId,
            "Insufficient memory at destination."
        );
    }

    // Check available CPU capacity.
    if (destination->cpuLoadNoLock() + original.cpu > 100.0) {
        return makeResult(
            MigrationStatus::InsufficientCPU,
            pid, sourceId, destinationId,
            "Insufficient CPU capacity at destination."
        );
    }

    // Reserve and freeze the original process.
    original.migrating = true;
    original.state = SUSPENDED;

    try {
        // Create a checkpoint of the original process.
        int savedPID = original.pid;
        double savedCPU = original.cpu;
        int savedMemory = original.memMB;
        int savedPages = original.numPages;

        vector<int> checkpointVersion(savedPages);
        vector<unsigned char> checkpointDirty(savedPages);

        // Pre-copy: copy all simulated memory pages.
        for (int i = 0; i < savedPages; i++) {
            checkpointVersion[i] = original.version[i];
            checkpointDirty[i] = original.dirty[i] ? 1 : 0;
        }

        // Allocate destination page arrays safely.
        unique_ptr<int[]> newVersion(new int[savedPages]);
        unique_ptr<bool[]> newDirty(new bool[savedPages]);

        // Restore the checkpoint at the destination.
        for (int i = 0; i < savedPages; i++) {
            newVersion[i] = checkpointVersion[i];
            newDirty[i] = checkpointDirty[i] != 0;
        }

        // Final transfer: copy pages marked dirty.
        for (int i = 0; i < savedPages; i++) {
            if (original.dirty[i]) {
                newVersion[i] = original.version[i];
                newDirty[i] = original.dirty[i];
            }
        }

        // Prepare the destination process using the original PID.
        Process& restored = destination->procs[destinationSlot];

        restored.clear();

        restored.pid = savedPID;
        restored.cpu = savedCPU;
        restored.memMB = savedMemory;
        restored.state = RESUMED;
        restored.migrating = false;
        restored.numPages = savedPages;
        restored.version = newVersion.release();
        restored.dirty = newDirty.release();

        destination->used[destinationSlot] = true;

        // Commit: remove the original only after restoration succeeds.
        original.clear();
        source->used[sourceSlot] = false;

    } catch (const bad_alloc&) {

        // Rollback: keep the original process on its source.
        original.state = RUNNING;
        original.migrating = false;

        return makeResult(
            MigrationStatus::MigrationFailed,
            pid, sourceId, destinationId,
            "Memory allocation failed. Original process was preserved."
        );

    } catch (...) {

        // Rollback any other failure before commit.
        original.state = RUNNING;
        original.migrating = false;

        return makeResult(
            MigrationStatus::MigrationFailed,
            pid, sourceId, destinationId,
            "Migration failed. Original process was preserved."
        );
    }

    return makeResult(
        MigrationStatus::Success,
        pid, sourceId, destinationId,
        "Migration completed successfully."
    );
}
