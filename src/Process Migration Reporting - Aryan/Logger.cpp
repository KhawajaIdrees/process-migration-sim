#include "Process Migration Reporting - Aryan/Logger.h"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <system_error>

namespace {
std::string formatTimestamp(const std::chrono::system_clock::time_point& timestamp) {
    const auto time = std::chrono::system_clock::to_time_t(timestamp);
    const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
        timestamp.time_since_epoch()) % 1000;
    std::tm localTime{};
#if defined(_WIN32)
    localtime_s(&localTime, &time);
#else
    localtime_r(&time, &localTime);
#endif
    std::ostringstream formatted;
    formatted << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S")
              << '.' << std::setfill('0') << std::setw(3) << milliseconds.count();
    return formatted.str();
}
} // namespace

Logger::Logger(const std::string& filePath) : logFilePath(filePath) {
    const std::filesystem::path parent = std::filesystem::path(logFilePath).parent_path();
    if (!parent.empty()) {
        std::error_code error;
        std::filesystem::create_directories(parent, error);
    }
}

bool Logger::log(const MigrationEvent& event) noexcept {
    try {
        std::lock_guard<std::mutex> lock(loggerMutex);
        std::ofstream output(logFilePath, std::ios::app);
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

const std::string& Logger::getLogFilePath() const noexcept {
    return logFilePath;
}
