#pragma once

#include <mutex>
#include <string>
#include "Process Migration Reporting - Aryan/MigrationEvent.h"

class Logger {
private:
    std::string logFilePath;
    std::mutex loggerMutex;

public:
    explicit Logger(const std::string& filePath = "logs/migration.log");
    bool log(const MigrationEvent& event) noexcept;
    const std::string& getLogFilePath() const noexcept;
};
