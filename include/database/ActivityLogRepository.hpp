#pragma once

#include "database/DatabaseManager.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace codearena::db {

struct ActivityLogRecord {
    std::string logId;
    std::string contestId; // empty for global events such as LOGIN / LOGOUT / ADMIN_ACTION
    std::string userId;
    std::string username;
    std::string eventType;
    std::string details;
    std::int64_t timestamp = 0;
};

class ActivityLogRepository {
public:
    explicit ActivityLogRepository(const DatabaseManager& dbManager);

    bool appendLog(const ActivityLogRecord& entry, std::string& errorOut) const;

    // Best-effort helper that generates logId + UTC timestamp and logs a warning on DB error.
    void logBestEffort(
        const std::string& userId,
        const std::string& username,
        const std::string& eventType,
        const std::string& details,
        const std::string& contestId = "") const;

    std::vector<ActivityLogRecord> listByContest(
        const std::string& contestId,
        const std::string& userIdFilter = "",
        const std::string& eventTypeFilter = "",
        int limit = 200) const;

private:
    const DatabaseManager& dbManager_;
};

} // namespace codearena::db
