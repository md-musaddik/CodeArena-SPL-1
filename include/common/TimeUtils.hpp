#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace codearena {

class TimeUtils {
public:
    static std::int64_t nowUtcEpoch();
    static std::string formatLocalDateTime(std::int64_t utcEpochSeconds);
    static std::string formatCountdown(std::int64_t remainingSeconds);

    // Parses "YYYY-MM-DD HH:MM" in local time into a UTC Unix epoch timestamp.
    static std::optional<std::int64_t> parseLocalDateTime(const std::string& text);
};

} // namespace codearena
