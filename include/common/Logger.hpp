#pragma once

#include <string>

namespace codearena {

enum class LogLevel {
    Info,
    Warn,
    ErrorLevel
};

class Logger {
public:
    static void log(LogLevel level, const std::string& message);
    static void info(const std::string& message);
    static void warn(const std::string& message);
    static void error(const std::string& message);
};

} // namespace codearena
