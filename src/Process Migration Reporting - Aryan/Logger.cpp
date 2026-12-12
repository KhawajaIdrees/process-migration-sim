#include "Process Migration Reporting - Aryan/Logger.h"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <system_error>

using namespace std;

namespace {
string formatTimestamp(const chrono::system_clock::time_point& timestamp) {
    const auto time = chrono::system_clock::to_time_t(timestamp);
    const auto milliseconds = chrono::duration_cast<chrono::milliseconds>(
        timestamp.time_since_epoch()) % 1000;
    tm localTime{};
#if defined(_WIN32)
    localtime_s(&localTime, &time);
#else
    localtime_r(&time, &localTime);
#endif
    ostringstream formatted;
    formatted << put_time(&localTime, "%Y-%m-%d %H:%M:%S")
              << '.' << setfill('0') << setw(3) << milliseconds.count();
    return formatted.str();
}
} // namespace

Logger::Logger(const string& filePath) : logFilePath(filePath) {
    const filesystem::path parent = filesystem::path(logFilePath).parent_path();
    if (!parent.empty()) {
        error_code error;
        filesystem::create_directories(parent, error);
    }
}

bool Logger::log(const MigrationEvent& event) noexcept {
    try {
        lock_guard<mutex> lock(loggerMutex);
        ofstream output(logFilePath, ios::app);
        if (!output.is_open())
            return false;

        const MigrationResult& result = event.result;
        output << formatTimestamp(event.timestamp)
               << " | " << migrationStatusToString(result.status)
               << " | PID=" << result.pid
               << " | SOURCE=" << result.sourceMachineId
               << " | DESTINATION=" << result.destinationMachineId
               << " | MESSAGE=" << result.message << '\n';
        return static_cast<bool>(output);
    }
    catch (...) {
        return false;
    }
}

const string& Logger::getLogFilePath() const noexcept {
    return logFilePath;
}
