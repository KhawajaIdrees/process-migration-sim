
#include "Process Migration Engine - Humza/Synchronization.h"
#include "Process Migration Engine - Humza/MigrationManager.h"

#include <utility>

using namespace std;

Synchronization::Synchronization(MigrationManager& manager)
    : stopping(false), activePID(-1), migrationManager(manager) {
}

Synchronization::~Synchronization() {
    stop();
}

void Synchronization::start() {
    lock_guard<mutex> lock(queueMutex);

    if (workerThread.joinable())
        return;

    stopping = false;
    workerThread = thread(&Synchronization::workerLoop, this);
}

bool Synchronization::submitRequest(const MigrationRequest& request) {
    {
        lock_guard<mutex> lock(queueMutex);

        if (stopping)
            return false;

        // Reject a PID already being processed.
        if (activePID == request.pid)
            return false;

        // Reject a PID already waiting in the queue.
        queue<MigrationRequest> pending = requestQueue;

        while (!pending.empty()) {
            if (pending.front().pid == request.pid)
                return false;

            pending.pop();
        }

        requestQueue.push(request);
    }

    queueCondition.notify_one();
    return true;
}

bool Synchronization::getResult(MigrationResult& result) {
    lock_guard<mutex> lock(queueMutex);

    if (resultQueue.empty())
        return false;

    result = resultQueue.front();
    resultQueue.pop();

    return true;
}

void Synchronization::workerLoop() {
    while (true) {
        MigrationRequest request;

        {
            unique_lock<mutex> lock(queueMutex);

            queueCondition.wait(lock, [this] {
                return stopping || !requestQueue.empty();
            });

            if (stopping && requestQueue.empty())
                return;

            request = requestQueue.front();
            requestQueue.pop();
            activePID = request.pid;
        }

        // Perform migration without holding the queue mutex.
        MigrationResult result = migrationManager.migrate(request);

        {
            lock_guard<mutex> lock(queueMutex);
            resultQueue.push(move(result));
            activePID = -1;
        }
    }
}

void Synchronization::stop() {
    {
        lock_guard<mutex> lock(queueMutex);
        stopping = true;
    }

    queueCondition.notify_all();

    if (workerThread.joinable())
        workerThread.join();
}
