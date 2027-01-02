#include "database/ActivityLogRepository.hpp"

#include "common/IdGenerator.hpp"
#include "common/Logger.hpp"
#include "common/TimeUtils.hpp"

#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <bsoncxx/document/view.hpp>
#include <bsoncxx/types.hpp>
#include <mongocxx/client.hpp>
#include <mongocxx/collection.hpp>
#include <mongocxx/database.hpp>
#include <mongocxx/options/find.hpp>

namespace codearena::db {

using bsoncxx::builder::basic::kvp;
using bsoncxx::builder::basic::make_document;

namespace {

std::string getStr(const bsoncxx::document::view& doc, const char* field) {
    auto elem = doc[field];
    if (elem && elem.type() == bsoncxx::type::k_string) {
        const auto sv = elem.get_string().value;
        return std::string(sv.data(), sv.size());
    }
    return "";
}

std::int64_t getInt64(const bsoncxx::document::view& doc, const char* field) {
    auto elem = doc[field];
    if (!elem) {
        return 0;
    }
    if (elem.type() == bsoncxx::type::k_int64) {
        return elem.get_int64().value;
    }
    if (elem.type() == bsoncxx::type::k_int32) {
        return static_cast<std::int64_t>(elem.get_int32().value);
    }
    return 0;
}

} // namespace

ActivityLogRepository::ActivityLogRepository(const DatabaseManager& dbManager)
    : dbManager_(dbManager) {}

bool ActivityLogRepository::appendLog(const ActivityLogRecord& entry, std::string& errorOut) const {
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["activity_logs"];

        bsoncxx::builder::basic::document doc;
        doc.append(
            kvp("logId", entry.logId),
            kvp("userId", entry.userId),
            kvp("username", entry.username),
            kvp("eventType", entry.eventType),
            kvp("details", entry.details),
            kvp("timestamp", entry.timestamp));
        if (!entry.contestId.empty()) {
            doc.append(kvp("contestId", entry.contestId));
        }

        col.insert_one(doc.view());
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to append activity log: ") + ex.what();
        return false;
    }
}

void ActivityLogRepository::logBestEffort(
    const std::string& userId,
    const std::string& username,
    const std::string& eventType,
    const std::string& details,
    const std::string& contestId) const {
    ActivityLogRecord entry;
    entry.logId = IdGenerator::generate("LOG");
    entry.contestId = contestId;
    entry.userId = userId;
    entry.username = username;
    entry.eventType = eventType;
    entry.details = details;
    entry.timestamp = TimeUtils::nowUtcEpoch();

    std::string err;
    if (!appendLog(entry, err)) {
        Logger::warn("ActivityLogRepository::logBestEffort failed: " + err);
    }
}

std::vector<ActivityLogRecord> ActivityLogRepository::listByContest(
    const std::string& contestId,
    const std::string& userIdFilter,
    const std::string& eventTypeFilter,
    int limit) const {
    std::vector<ActivityLogRecord> records;
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["activity_logs"];

        bsoncxx::builder::basic::document filter;
        if (!contestId.empty()) {
            filter.append(kvp("contestId", contestId));
        }
        if (!userIdFilter.empty()) {
            filter.append(kvp("userId", userIdFilter));
        }
        if (!eventTypeFilter.empty() && eventTypeFilter != "ALL") {
            filter.append(kvp("eventType", eventTypeFilter));
        }

        mongocxx::options::find opts;
        opts.sort(make_document(kvp("timestamp", -1)));
        if (limit > 0) {
            opts.limit(limit);
        }

        auto cursor = col.find(filter.view(), opts);
        for (const auto& doc : cursor) {
            ActivityLogRecord r;
            r.logId = getStr(doc, "logId");
            r.contestId = getStr(doc, "contestId");
            r.userId = getStr(doc, "userId");
            r.username = getStr(doc, "username");
            r.eventType = getStr(doc, "eventType");
            r.details = getStr(doc, "details");
            r.timestamp = getInt64(doc, "timestamp");
            records.push_back(std::move(r));
        }
    } catch (const std::exception& ex) {
        Logger::error(std::string("ActivityLogRepository::listByContest failed: ") + ex.what());
    }
    return records;
}

} // namespace codearena::db
