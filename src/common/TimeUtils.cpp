#include "common/TimeUtils.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace codearena {

namespace {
bool toLocalTm(std::time_t t, std::tm& out) {
#if defined(_WIN32)
    return ::localtime_s(&out, &t) == 0;
#else
    return ::localtime_r(&t, &out) != nullptr;
#endif
}
} // namespace

std::int64_t TimeUtils::nowUtcEpoch() {
    const auto now = std::chrono::system_clock::now();
    return std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
}

std::string TimeUtils::formatLocalDateTime(std::int64_t utcEpochSeconds) {
    const auto t = static_cast<std::time_t>(utcEpochSeconds);
    std::tm tmBuf{};
    if (!toLocalTm(t, tmBuf)) {
        return "0000-00-00 00:00:00";
    }
    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string TimeUtils::formatCountdown(std::int64_t remainingSeconds) {
    if (remainingSeconds < 0) {
        remainingSeconds = 0;
    }
    const std::int64_t hrs = remainingSeconds / 3600;
    const std::int64_t mins = (remainingSeconds % 3600) / 60;
    const std::int64_t secs = remainingSeconds % 60;

    std::ostringstream oss;
    oss << std::setw(2) << std::setfill('0') << hrs << ':'
        << std::setw(2) << std::setfill('0') << mins << ':'
        << std::setw(2) << std::setfill('0') << secs;
    return oss.str();
}

std::optional<std::int64_t> TimeUtils::parseLocalDateTime(const std::string& text) {
    std::tm tmBuf{};
    std::istringstream iss(text);
    iss >> std::get_time(&tmBuf, "%Y-%m-%d %H:%M");
    if (iss.fail()) {
        return std::nullopt;
    }
    tmBuf.tm_sec = 0;
    tmBuf.tm_isdst = -1;
    const std::time_t t = std::mktime(&tmBuf);
    if (t == static_cast<std::time_t>(-1)) {
        return std::nullopt;
    }
    return static_cast<std::int64_t>(t);
}

} // namespace codearena
