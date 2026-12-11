#pragma once

#include <iosfwd>
#include "Process Migration Reporting - Aryan/Logger.h"
#include "Process Migration Reporting - Aryan/MigrationHistory.h"

class MigrationReporter {
private:
    Logger& logger;
    MigrationHistory& history;

public:
    MigrationReporter(Logger& migrationLogger, MigrationHistory& migrationHistory);
    void report(const MigrationResult& result, std::ostream& output);
    void printHistory(std::ostream& output) const;
    void printSummary(std::ostream& output) const;
};
