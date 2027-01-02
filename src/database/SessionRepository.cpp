#include "database/SessionRepository.hpp"

#include "common/Logger.hpp"

#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <bsoncxx/document/view.hpp>
#include <bsoncxx/types.hpp>
#include <chrono>
#include <mongocxx/client.hpp>
#include <mongocxx/collection.hpp>
#include <mongocxx/database.hpp>

namespace codearena::db {

using bsoncxx::builder::basic::kvp;
using bsoncxx::builder::basic::make_document;

namespace {

bsoncxx::types::b_date toBsonDate(std::int64_t utcSeconds) {
    return bsoncxx::types::b_date{std::chrono::seconds{utcSeconds}};
}

std::int64_t fromBsonDateOrInt(const bsoncxx::document::view& doc, const char* field) {
    auto elem = doc[field];
    if (!elem) {
        return 0;
    }
    if (elem.type() == bsoncxx::type::k_date) {
        return std::chrono::duration_cast<std::chrono::seconds>(elem.get_date().value).count();
    }
    if (elem.type() == bsoncxx::type::k_int64) {
        return elem.get_int64().value;
    }
    return 0;
}

std::string getStr(const bsoncxx::document::view& doc, const char* field) {
    auto elem = doc[field];
    if (elem && elem.type() == bsoncxx::type::k_string) {
        const auto sv = elem.get_string().value;
        return std::string(sv.data(), sv.size());
    }
    return "";
}

SessionRecord fromBson(const bsoncxx::document::view& doc) {
    SessionRecord s;
    s.token = getStr(doc, "token");
    s.userId = getStr(doc, "userId");
    s.role = getStr(doc, "role");
    s.clientType = getStr(doc, "clientType");
    s.createdAt = fromBsonDateOrInt(doc, "createdAt");
    s.lastActiveAt = fromBsonDateOrInt(doc, "lastActiveAt");
    s.expiresAt = fromBsonDateOrInt(doc, "expiresAt");
    auto revElem = doc["isRevoked"];
    if (revElem && revElem.type() == bsoncxx::type::k_bool) {
        s.isRevoked = revElem.get_bool().value;
    }
    return s;
}

} // namespace

SessionRepository::SessionRepository(const DatabaseManager& dbManager)
    : dbManager_(dbManager) {}

bool SessionRepository::createSession(const SessionRecord& session, std::string& errorOut) const {
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["sessions"];

        col.insert_one(make_document(
            kvp("token", session.token),
            kvp("userId", session.userId),
            kvp("role", session.role),
            kvp("clientType", session.clientType),
            kvp("createdAt", toBsonDate(session.createdAt)),
            kvp("lastActiveAt", toBsonDate(session.lastActiveAt)),
            kvp("expiresAt", toBsonDate(session.expiresAt)),
            kvp("isRevoked", session.isRevoked)));
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to create session: ") + ex.what();
        return false;
    }
}

std::optional<SessionRecord> SessionRepository::findValidByToken(
    const std::string& token,
    std::int64_t nowUtc) const {
    if (token.empty()) {
        return std::nullopt;
    }
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["sessions"];
        auto result = col.find_one(make_document(
            kvp("token", token),
            kvp("isRevoked", false),
            kvp("expiresAt", make_document(kvp("$gt", toBsonDate(nowUtc))))));
        if (result) {
            return fromBson(result->view());
        }
    } catch (const std::exception& ex) {
        Logger::error(std::string("SessionRepository::findValidByToken failed: ") + ex.what());
    }
    return std::nullopt;
}

std::optional<SessionRecord> SessionRepository::findByToken(const std::string& token) const {
    if (token.empty()) {
        return std::nullopt;
    }
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["sessions"];
        auto result = col.find_one(make_document(kvp("token", token)));
        if (result) {
            return fromBson(result->view());
        }
    } catch (const std::exception& ex) {
        Logger::error(std::string("SessionRepository::findByToken failed: ") + ex.what());
    }
    return std::nullopt;
}

bool SessionRepository::touchLastActive(const std::string& token, std::int64_t nowUtc) const {
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["sessions"];
        col.update_one(
            make_document(kvp("token", token)),
            make_document(kvp("$set", make_document(kvp("lastActiveAt", toBsonDate(nowUtc))))));
        return true;
    } catch (const std::exception& ex) {
        Logger::warn(std::string("SessionRepository::touchLastActive failed: ") + ex.what());
        return false;
    }
}

bool SessionRepository::revokeToken(const std::string& token) const {
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["sessions"];
        auto res = col.update_one(
            make_document(kvp("token", token)),
            make_document(kvp("$set", make_document(kvp("isRevoked", true)))));
        return res && res->matched_count() > 0;
    } catch (const std::exception& ex) {
        Logger::error(std::string("SessionRepository::revokeToken failed: ") + ex.what());
        return false;
    }
}

bool SessionRepository::revokeAllForUser(const std::string& userId) const {
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["sessions"];
        col.update_many(
            make_document(kvp("userId", userId), kvp("isRevoked", false)),
            make_document(kvp("$set", make_document(kvp("isRevoked", true)))));
        return true;
    } catch (const std::exception& ex) {
        Logger::error(std::string("SessionRepository::revokeAllForUser failed: ") + ex.what());
        return false;
    }
}

bool SessionRepository::revokeAllExceptToken(
    const std::string& userId,
    const std::string& keepToken) const {
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["sessions"];
        col.update_many(
            make_document(
                kvp("userId", userId),
                kvp("isRevoked", false),
                kvp("token", make_document(kvp("$ne", keepToken)))),
            make_document(kvp("$set", make_document(kvp("isRevoked", true)))));
        return true;
    } catch (const std::exception& ex) {
        Logger::error(std::string("SessionRepository::revokeAllExceptToken failed: ") + ex.what());
        return false;
    }
}

} // namespace codearena::db
