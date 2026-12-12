#pragma once

#include <mutex>
#include <string>
#include "Process Migration Reporting - Aryan/MigrationEvent.h"

using namespace std;

class Logger {
private:
    string logFilePath;
    mutex loggerMutex;

public:
    explicit Logger(const string& filePath = "logs/migration.log");
    bool log(const MigrationEvent& event) noexcept;
    const string& getLogFilePath() const noexcept;
};
