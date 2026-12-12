#pragma once

#include <iosfwd>
#include "Process Migration Reporting - Aryan/Logger.h"
#include "Process Migration Reporting - Aryan/MigrationHistory.h"

using namespace std;

class MigrationReporter {
private:
    Logger& logger;
    MigrationHistory& history;

public:
    MigrationReporter(Logger& migrationLogger, MigrationHistory& migrationHistory);
    void report(const MigrationResult& result, ostream& output);
    void printHistory(ostream& output) const;
    void printSummary(ostream& output) const;
};
