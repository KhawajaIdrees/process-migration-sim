
#include "Process Migration Recommender - Nishaat/Scheduler.h"

#include <iostream>
#include <chrono>
#include <iomanip>

using namespace std;

Scheduler::Scheduler(MachineManager& mm, Synchronization& sync, double limit)
    : machines(mm),
      synchronization(sync),
      threshold(limit),
      running(false),
      recommendationPending(false),
      recommendedPID(-1),
      recommendedSource(-1),
      recommendedDestination(-1),
      recommendedLoad(0.0),
      lastPID(-1),
      lastDestination(-1) {
}

Scheduler::~Scheduler() {
    stop();
}

void Scheduler::start() {

    if (running)
        return;

    running = true;

    schedulerThread = thread(&Scheduler::run, this);
}

void Scheduler::stop() {

    running = false;

    waitCondition.notify_all();

    if (schedulerThread.joinable())
        schedulerThread.join();
}

void Scheduler::setThreshold(double limit) {

    if (limit >= 0 && limit <= 100)
        threshold.store(limit);
}

void Scheduler::run() {

    while (running) {

        scheduleOnce();

        unique_lock<mutex> lock(waitMutex);

        waitCondition.wait_for(
            lock,
            chrono::seconds(1),
            [this] { return !running.load(); }
        );
    }
}


// AUTOMATIC SCHEDULING

void Scheduler::scheduleOnce() {

    int selectedPID = -1;

    int sourceID = -1;

    int destinationID = -1;

    double highestLoad = threshold.load();

    double lowestLoad = 101.0;

    {
        // Lock all machines in ID order.

        AllMachinesLock lock(machines, true);

        // STEP 1: Find overloaded machine.

        for (int i = 1; i <= machines.count(); i++) {

            Machine* source = machines.getMachine(i);

            if (source == NULL)
                continue;

            double totalLoad = source->totalLoadNoLock();

            if (totalLoad <= threshold.load())
                continue;

            if (totalLoad < highestLoad)
                continue;

            // STEP 2: Find heaviest process.

            int heaviestSlot = -1;

            double highestScore = -1;

            for (int j = 0; j < MAX_PROCS; j++) {

                if (!source->used[j])
                    continue;

                Process& p = source->procs[j];

                if (p.migrating || p.state != RUNNING)
                    continue;

                double score = p.score(source->memCapacityMB);

                if (score > highestScore) {

                    highestScore = score;

                    heaviestSlot = j;
                }
            }

            if (heaviestSlot == -1)
                continue;

            Process& selected = source->procs[heaviestSlot];

            // STEP 3: Find lightest destination.

            int bestMachine = -1;

            double bestLoad = 101.0;

            for (int j = 1; j <= machines.count(); j++) {

                Machine* destination = machines.getMachine(j);

                if (destination == NULL)
                    continue;

                // Destination cannot be the source.

                if (destination->id == source->id)
                    continue;

                // Check free process slot.

                if (destination->freeSlot() == -1)
                    continue;

                // Check memory capacity.

                if (destination->memUsedNoLock() + selected.memMB >
                    destination->memCapacityMB)
                    continue;

                // Check CPU capacity.

                if (destination->cpuLoadNoLock() + selected.cpu > 100.0)
                    continue;

                // Calculate total load.

                double load = destination->totalLoadNoLock();

                if (load < bestLoad) {

                    bestLoad = load;

                    bestMachine = destination->id;
                }
            }

            if (bestMachine != -1 && totalLoad >= highestLoad) {

                highestLoad = totalLoad;

                lowestLoad = bestLoad;

                selectedPID = selected.pid;

                sourceID = source->id;

                destinationID = bestMachine;
            }
        }
    }

    // STEP 4: Check if a recommendation exists.

    if (selectedPID == -1) {

        lastPID = -1;

        lastDestination = -1;

        return;
    }

    // Avoid repeating the same recommendation.

    if (selectedPID == lastPID &&
        destinationID == lastDestination)
        return;

    // Send the automatic migration request to the worker queue.
    MigrationRequest request{selectedPID, sourceID, destinationID};

    if (!synchronization.submitRequest(request))
        return;

    lastPID = selectedPID;

    lastDestination = destinationID;

    // STEP 5: Save recommendation instead of printing it.

    {
        lock_guard<mutex> lock(recommendationMutex);

        recommendedPID = selectedPID;

        recommendedSource = sourceID;

        recommendedDestination = destinationID;

        recommendedLoad = lowestLoad;

        recommendationPending = true;
    }
}


// DISPLAY SCHEDULER RECOMMENDATION
// This function must be called from main.cpp.

bool Scheduler::showRecommendationIfDue() {

    int pid;

    int source;

    int destination;

    double load;

    {
        lock_guard<mutex> lock(recommendationMutex);

        if (!recommendationPending)
            return false;

        pid = recommendedPID;

        source = recommendedSource;

        destination = recommendedDestination;

        load = recommendedLoad;

        recommendationPending = false;
    }

    cout << "\n===== SCHEDULER RECOMMENDATION =====\n";

    cout << "Overloaded Machine: " << source << "\n";

    cout << "Selected Process PID: " << pid << "\n";

    cout << "Destination Machine: " << destination << "\n";

    cout << fixed << setprecision(1);

    cout << "Destination Total Load: " << load << "%\n";

    cout << "Automatic migration request queued.\n";

    cout << "====================================\n\n";

    return true;
}


// MANUAL MIGRATION

bool Scheduler::manualMigration(int pid, int destinationId) {

    int sourceId = -1;

    {
        AllMachinesLock lock(machines, true);

        Machine* destination = machines.getMachine(destinationId);

        if (destination == NULL) {

            cout << "Invalid destination machine.\n";

            return false;
        }

        Machine* source = NULL;

        int slot = -1;

        // Find process.

        for (int i = 1; i <= machines.count(); i++) {

            Machine* m = machines.getMachine(i);

            int foundSlot = m->findSlot(pid);

            if (foundSlot != -1) {

                source = m;

                slot = foundSlot;

                break;
            }
        }

        if (source == NULL) {

            cout << "PID not found.\n";

            return false;
        }

        Process& p = source->procs[slot];

        if (p.migrating) {

            cout << "Process is already migrating.\n";

            return false;
        }

        if (p.state != RUNNING) {

            cout << "Process is not running.\n";

            return false;
        }

        if (source->id == destinationId) {

            cout << "Source and destination cannot be same.\n";

            return false;
        }

        if (destination->freeSlot() == -1) {

            cout << "Destination process table is full.\n";

            return false;
        }

        if (destination->memUsedNoLock() + p.memMB >
            destination->memCapacityMB) {

            cout << "Insufficient memory at destination.\n";

            return false;
        }

        if (destination->cpuLoadNoLock() + p.cpu > 100.0) {

            cout << "Insufficient CPU capacity at destination.\n";

            return false;
        }

        sourceId = source->id;
    }

    MigrationRequest request{pid, sourceId, destinationId};

    if (!synchronization.submitRequest(request)) {
        cout << "Request was not queued. This PID may already have a pending migration.\n";
        return false;
    }

    cout << "\nManual migration request queued.\n";
    cout << "PID: " << pid << "\n";
    cout << "Source Machine: " << sourceId << "\n";
    cout << "Destination Machine: " << destinationId << "\n";

    return true;
}
