#include "common/Logger.hpp"
#include "common/TimeUtils.hpp"

#include <iostream>
#include <mutex>

namespace codearena {

namespace {
std::mutex gLogMutex;

const char* levelLabel(LogLevel level) {
    switch (level) {
        case LogLevel::Info: return "INFO";
        case LogLevel::Warn: return "WARN";
        case LogLevel::ErrorLevel: return "ERROR";
    }
    return "INFO";
}
} // namespace

void Logger::log(LogLevel level, const std::string& message) {
    std::lock_guard<std::mutex> lock(gLogMutex);
    auto& stream = (level == LogLevel::ErrorLevel) ? std::cerr : std::cout;
    stream << "[" << TimeUtils::formatLocalDateTime(TimeUtils::nowUtcEpoch()) << "] ["
           << levelLabel(level) << "] " << message << std::endl;
}

void Logger::info(const std::string& message) { log(LogLevel::Info, message); }
void Logger::warn(const std::string& message) { log(LogLevel::Warn, message); }
void Logger::error(const std::string& message) { log(LogLevel::ErrorLevel, message); }

} // namespace codearena
