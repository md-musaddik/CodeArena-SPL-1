#include "database/UserRepository.hpp"

#include "common/Logger.hpp"

#include <algorithm>
#include <bsoncxx/builder/basic/array.hpp>
#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <bsoncxx/document/view.hpp>
#include <bsoncxx/types.hpp>
#include <cctype>
#include <mongocxx/client.hpp>
#include <mongocxx/collection.hpp>
#include <mongocxx/database.hpp>
#include <mongocxx/exception/bulk_write_exception.hpp>
#include <mongocxx/exception/exception.hpp>
#include <mongocxx/options/find.hpp>

namespace codearena::db {

using bsoncxx::builder::basic::kvp;
using bsoncxx::builder::basic::make_array;
using bsoncxx::builder::basic::make_document;

namespace {

std::string getStr(const bsoncxx::document::view& doc, const char* field, const std::string& fallback = "") {
    auto elem = doc[field];
    if (elem && elem.type() == bsoncxx::type::k_string) {
        const auto sv = elem.get_string().value;
        return std::string(sv.data(), sv.size());
    }
    return fallback;
}

std::int64_t getInt64(const bsoncxx::document::view& doc, const char* field, std::int64_t fallback = 0) {
    auto elem = doc[field];
    if (!elem) {
        return fallback;
    }
    if (elem.type() == bsoncxx::type::k_int64) {
        return elem.get_int64().value;
    }
    if (elem.type() == bsoncxx::type::k_int32) {
        return static_cast<std::int64_t>(elem.get_int32().value);
    }
    return fallback;
}

std::vector<std::string> getStringArray(const bsoncxx::document::view& doc, const char* field) {
    std::vector<std::string> result;
    auto elem = doc[field];
    if (elem && elem.type() == bsoncxx::type::k_array) {
        for (const auto& item : elem.get_array().value) {
            if (item.type() == bsoncxx::type::k_string) {
                const auto sv = item.get_string().value;
                result.emplace_back(sv.data(), sv.size());
            }
        }
    }
    return result;
}

UserRecord fromBson(const bsoncxx::document::view& doc) {
    UserRecord u;
    u.userId = getStr(doc, "userId");
    u.username = getStr(doc, "username");
    u.fullName = getStr(doc, "fullName");
    u.role = getStr(doc, "role", "STUDENT");
    u.studentId = getStr(doc, "studentId");
    u.department = getStr(doc, "department");
    u.passwordHash = getStr(doc, "passwordHash");
    u.passwordSalt = getStr(doc, "passwordSalt");
    u.status = getStr(doc, "status", "ACTIVE");
    u.enrolledContests = getStringArray(doc, "enrolledContests");
    u.managedContests = getStringArray(doc, "managedContests");
    u.createdAt = getInt64(doc, "createdAt");
    u.updatedAt = getInt64(doc, "updatedAt");
    return u;
}

std::string toLowerCopy(const std::string& input) {
    std::string out = input;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

bool containsCaseInsensitive(const std::string& haystack, const std::string& lowerNeedle) {
    if (lowerNeedle.empty()) {
        return true;
    }
    return toLowerCopy(haystack).find(lowerNeedle) != std::string::npos;
}

} // namespace

nlohmann::json UserRecord::toPublicJson(bool includeContestLists) const {
    nlohmann::json j = {
        {"userId", userId},
        {"username", username},
        {"fullName", fullName},
        {"role", role},
        {"studentId", studentId},
        {"department", department},
        {"status", status},
        {"createdAt", createdAt}
    };
    if (includeContestLists) {
        j["enrolledContests"] = enrolledContests;
        j["managedContests"] = managedContests;
    }
    return j;
}

UserRepository::UserRepository(const DatabaseManager& dbManager)
    : dbManager_(dbManager) {}

bool UserRepository::insert(const UserRecord& user, std::string& errorOut, bool& isDuplicateOut) const {
    isDuplicateOut = false;
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["users"];

        bsoncxx::builder::basic::array enrolledArr;
        for (const auto& cId : user.enrolledContests) {
            enrolledArr.append(cId);
        }
        bsoncxx::builder::basic::array managedArr;
        for (const auto& cId : user.managedContests) {
            managedArr.append(cId);
        }

        bsoncxx::builder::basic::document doc;
        doc.append(
            kvp("userId", user.userId),
            kvp("username", user.username),
            kvp("fullName", user.fullName),
            kvp("role", user.role));

        // Omit studentId when empty so MongoDB's sparse unique index permits multiple instructors/admins.
        if (!user.studentId.empty()) {
            doc.append(kvp("studentId", user.studentId));
        }

        doc.append(
            kvp("department", user.department),
            kvp("passwordHash", user.passwordHash),
            kvp("passwordSalt", user.passwordSalt),
            kvp("status", user.status),
            kvp("enrolledContests", enrolledArr.extract()),
            kvp("managedContests", managedArr.extract()),
            kvp("createdAt", user.createdAt),
            kvp("updatedAt", user.updatedAt));

        col.insert_one(doc.view());
        return true;
    } catch (const mongocxx::bulk_write_exception& ex) {
        const std::string msg = ex.what();
        if (msg.find("E11000") != std::string::npos || msg.find("duplicate key") != std::string::npos) {
            isDuplicateOut = true;
            errorOut = "Duplicate username or studentId";
        } else {
            errorOut = "Database write error: " + msg;
        }
        return false;
    } catch (const std::exception& ex) {
        const std::string msg = ex.what();
        if (msg.find("E11000") != std::string::npos || msg.find("duplicate key") != std::string::npos) {
            isDuplicateOut = true;
            errorOut = "Duplicate username or studentId";
        } else {
            errorOut = "Failed to insert user: " + msg;
        }
        return false;
    }
}

std::optional<UserRecord> UserRepository::findByUsername(const std::string& username) const {
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["users"];
        auto result = col.find_one(make_document(kvp("username", username)));
        if (result) {
            return fromBson(result->view());
        }
    } catch (const std::exception& ex) {
        Logger::error(std::string("UserRepository::findByUsername failed: ") + ex.what());
    }
    return std::nullopt;
}

std::optional<UserRecord> UserRepository::findByUserId(const std::string& userId) const {
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["users"];
        auto result = col.find_one(make_document(kvp("userId", userId)));
        if (result) {
            return fromBson(result->view());
        }
    } catch (const std::exception& ex) {
        Logger::error(std::string("UserRepository::findByUserId failed: ") + ex.what());
    }
    return std::nullopt;
}

std::optional<UserRecord> UserRepository::findByStudentId(const std::string& studentId) const {
    if (studentId.empty()) {
        return std::nullopt;
    }
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["users"];
        auto result = col.find_one(make_document(kvp("studentId", studentId)));
        if (result) {
            return fromBson(result->view());
        }
    } catch (const std::exception& ex) {
        Logger::error(std::string("UserRepository::findByStudentId failed: ") + ex.what());
    }
    return std::nullopt;
}

std::vector<UserRecord> UserRepository::listUsers(
    const std::string& roleFilter,
    const std::string& statusFilter,
    const std::string& search) const {
    std::vector<UserRecord> users;
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["users"];

        bsoncxx::builder::basic::document filter;
        if (!roleFilter.empty() && roleFilter != "ALL") {
            filter.append(kvp("role", roleFilter));
        }
        if (!statusFilter.empty() && statusFilter != "ALL") {
            filter.append(kvp("status", statusFilter));
        }

        mongocxx::options::find opts;
        opts.sort(make_document(kvp("createdAt", -1)));

        const std::string lowerSearch = toLowerCopy(search);
        auto cursor = col.find(filter.view(), opts);
        for (const auto& doc : cursor) {
            UserRecord record = fromBson(doc);
            if (!lowerSearch.empty()) {
                const bool matched =
                    containsCaseInsensitive(record.username, lowerSearch) ||
                    containsCaseInsensitive(record.fullName, lowerSearch) ||
                    containsCaseInsensitive(record.studentId, lowerSearch) ||
                    containsCaseInsensitive(record.userId, lowerSearch);
                if (!matched) {
                    continue;
                }
            }
            users.push_back(std::move(record));
        }
    } catch (const std::exception& ex) {
        Logger::error(std::string("UserRepository::listUsers failed: ") + ex.what());
    }
    return users;
}

bool UserRepository::updateProfile(
    const std::string& userId,
    const std::string& fullName,
    const std::optional<std::string>& department,
    std::int64_t updatedAt,
    std::string& errorOut) const {
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["users"];

        bsoncxx::builder::basic::document setFields;
        setFields.append(kvp("fullName", fullName), kvp("updatedAt", updatedAt));
        if (department.has_value()) {
            setFields.append(kvp("department", *department));
        }

        auto res = col.update_one(
            make_document(kvp("userId", userId)),
            make_document(kvp("$set", setFields.extract())));
        if (!res || res->matched_count() == 0) {
            errorOut = "User not found";
            return false;
        }
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to update profile: ") + ex.what();
        return false;
    }
}

bool UserRepository::updatePassword(
    const std::string& userId,
    const std::string& passwordHash,
    const std::string& passwordSalt,
    std::int64_t updatedAt,
    std::string& errorOut) const {
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["users"];

        auto res = col.update_one(
            make_document(kvp("userId", userId)),
            make_document(kvp(
                "$set",
                make_document(
                    kvp("passwordHash", passwordHash),
                    kvp("passwordSalt", passwordSalt),
                    kvp("updatedAt", updatedAt)))));
        if (!res || res->matched_count() == 0) {
            errorOut = "User not found";
            return false;
        }
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to update password: ") + ex.what();
        return false;
    }
}

bool UserRepository::updateStatus(
    const std::string& userId,
    const std::string& status,
    std::int64_t updatedAt,
    std::string& errorOut) const {
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["users"];

        auto res = col.update_one(
            make_document(kvp("userId", userId)),
            make_document(kvp(
                "$set",
                make_document(kvp("status", status), kvp("updatedAt", updatedAt)))));
        if (!res || res->matched_count() == 0) {
            errorOut = "User not found";
            return false;
        }
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to update status: ") + ex.what();
        return false;
    }
}

} // namespace codearena::db
