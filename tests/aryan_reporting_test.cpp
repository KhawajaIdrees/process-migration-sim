#include "Process Migration Reporting - Aryan/Logger.h"
#include "Process Migration Reporting - Aryan/MigrationHistory.h"
#include "Process Migration Reporting - Aryan/MigrationReporter.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <system_error>

namespace {
void require(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "TEST FAILED: " << message << '\n';
        std::exit(1);
    }
}

std::size_t countLines(const std::string& filePath) {
    std::ifstream input(filePath);
    std::size_t lines = 0;
    std::string line;
    while (std::getline(input, line))
        ++lines;
    return lines;
}
} // namespace

int main() {
    const std::filesystem::path logPath =
        std::filesystem::temp_directory_path() / "migration_sim_aryan_test.log";
    std::error_code error;
    std::filesystem::remove(logPath, error);

    Logger logger(logPath.string());
    MigrationHistory history;
    MigrationReporter reporter(logger, history);
    std::ostringstream displayedOutput;

    const MigrationResult success{
        MigrationStatus::Success, 42, 1, 2, "Migration completed."};
    const MigrationResult failure{
        MigrationStatus::InsufficientMemory, 43, 1, 3,
        "Destination does not have enough memory."};

    reporter.report(success, displayedOutput);
    reporter.report(failure, displayedOutput);
    reporter.printHistory(displayedOutput);
    reporter.printSummary(displayedOutput);

    const MigrationSummary summary = history.getSummary();
    require(summary.total == 2, "history should contain both migration results");
    require(summary.successful == 1, "history should count one successful migration");
    require(summary.failed == 1, "history should count one failed migration");
    require(history.getEvents().size() == 2, "event snapshot should contain two events");

    const std::string reportText = displayedOutput.str();
    require(reportText.find("SUCCESS") != std::string::npos,
            "report should display successful status");
    require(reportText.find("INSUFFICIENT MEMORY") != std::string::npos,
            "report should display the specific failure status");
    require(reportText.find("PID=42") != std::string::npos,
            "history should display recorded process IDs");
    require(reportText.find("Total migrations: 2") != std::string::npos,
            "summary should display total migration count");

    require(std::filesystem::exists(logPath), "logger should create the log file");
    require(countLines(logPath.string()) == 2,
            "logger should append one line for each migration result");

    std::ifstream logInput(logPath);
    const std::string logContents(
        (std::istreambuf_iterator<char>(logInput)), std::istreambuf_iterator<char>());
    require(logContents.find("PID=42") != std::string::npos,
            "log should include the first process ID");
    require(logContents.find("PID=43") != std::string::npos,
            "log should include the second process ID");

    std::filesystem::remove(logPath, error);
    std::cout << "All Person 4 reporting tests passed.\n";
    return 0;
}
