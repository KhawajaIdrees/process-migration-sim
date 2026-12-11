#include "Process Migration Reporting - Aryan/MigrationReporter.h"
#include <ostream>
#include <cstddef>
#include <vector>

MigrationReporter::MigrationReporter(Logger& migrationLogger, MigrationHistory& migrationHistory)
    : logger(migrationLogger), history(migrationHistory) {}

void MigrationReporter::report(const MigrationResult& result, std::ostream& output) {
    const MigrationEvent event(result);
    history.addEvent(event);
    const bool logged = logger.log(event);

    output << "\n===== MIGRATION RESULT =====\n"
           << "PID: " << result.pid << '\n'
           << "Source Machine: " << result.sourceMachineId << '\n'
           << "Destination Machine: " << result.destinationMachineId << '\n'
           << "Status: " << migrationStatusToString(result.status) << '\n'
           << "Message: " << result.message << '\n';
    if (!logged)
        output << "Warning: migration result could not be written to the log file.\n";
    output << "============================\n";
}

void MigrationReporter::printHistory(std::ostream& output) const {
    const std::vector<MigrationEvent> events = history.getEvents();

    output << "\n===== MIGRATION HISTORY =====\n";
    if (events.empty()) {
        output << "No migration results recorded yet.\n";
    }
    else {
        for (std::size_t index = 0; index < events.size(); ++index) {
            const MigrationResult& result = events[index].result;
            output << (index + 1) << ". PID=" << result.pid
                   << " | SOURCE=" << result.sourceMachineId
                   << " | DESTINATION=" << result.destinationMachineId
                   << " | STATUS=" << migrationStatusToString(result.status)
                   << " | MESSAGE=" << result.message << '\n';
        }
    }
    output << "==============================\n";
}

void MigrationReporter::printSummary(std::ostream& output) const {
    const MigrationSummary summary = history.getSummary();
    output << "\n===== MIGRATION REPORT SUMMARY =====\n"
           << "Total migrations: " << summary.total << '\n'
           << "Successful migrations: " << summary.successful << '\n'
           << "Failed migrations: " << summary.failed << '\n'
           << "====================================\n";
}
