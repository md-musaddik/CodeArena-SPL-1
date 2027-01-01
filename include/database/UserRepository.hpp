#pragma once

#include "database/DatabaseManager.hpp"

#include <cstdint>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

namespace codearena::db {

struct UserRecord {
    std::string userId;
    std::string username;
    std::string fullName;
    std::string role;       // "STUDENT" | "INSTRUCTOR" | "ADMIN"
    std::string studentId;  // non-empty for STUDENT; omitted from BSON when empty (sparse unique index)
    std::string department; // non-empty for INSTRUCTOR / ADMIN
    std::string passwordHash;
    std::string passwordSalt;
    std::string status = "ACTIVE"; // "ACTIVE" | "SUSPENDED"
    std::vector<std::string> enrolledContests;
    std::vector<std::string> managedContests;
    std::int64_t createdAt = 0;
    std::int64_t updatedAt = 0;

    // Public JSON view matching docs/PROTOCOL.md — NEVER emits passwordHash or passwordSalt.
    nlohmann::json toPublicJson(bool includeContestLists = false) const;
};

class UserRepository {
public:
    explicit UserRepository(const DatabaseManager& dbManager);

    bool insert(const UserRecord& user, std::string& errorOut, bool& isDuplicateOut) const;

    std::optional<UserRecord> findByUsername(const std::string& username) const;
    std::optional<UserRecord> findByUserId(const std::string& userId) const;
    std::optional<UserRecord> findByStudentId(const std::string& studentId) const;

    std::vector<UserRecord> listUsers(
        const std::string& roleFilter,
        const std::string& statusFilter,
        const std::string& search) const;

    bool updateProfile(
        const std::string& userId,
        const std::string& fullName,
        const std::optional<std::string>& department,
        std::int64_t updatedAt,
        std::string& errorOut) const;

    bool updatePassword(
        const std::string& userId,
        const std::string& passwordHash,
        const std::string& passwordSalt,
        std::int64_t updatedAt,
        std::string& errorOut) const;

    bool updateStatus(
        const std::string& userId,
        const std::string& status,
        std::int64_t updatedAt,
        std::string& errorOut) const;

private:
    const DatabaseManager& dbManager_;
};

} // namespace codearena::db
