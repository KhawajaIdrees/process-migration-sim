
#pragma once

#include <queue>
#include <mutex>
#include <condition_variable>
#include <thread>

#include "Process Migration Engine - Humza/MigrationRequest.h"
#include "Process Migration Engine - Humza/MigrationResult.h"

class MigrationManager;

class Synchronization {
private:
    std::queue<MigrationRequest> requestQueue;
    std::queue<MigrationResult> resultQueue;

    std::mutex queueMutex;
    std::condition_variable queueCondition;

    std::thread workerThread;
    bool stopping;
    int activePID;

    MigrationManager& migrationManager;

    void workerLoop();

public:
    Synchronization(MigrationManager& manager);
    ~Synchronization();

    void start();
    bool submitRequest(const MigrationRequest& request);
    bool getResult(MigrationResult& result);
    void stop();
};
