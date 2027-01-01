#pragma once

#include "database/DatabaseManager.hpp"

#include <cstdint>
#include <optional>
#include <string>

namespace codearena::db {

struct SessionRecord {
    std::string token;
    std::string userId;
    std::string role;
    std::string clientType; // "STUDENT_CLI" | "TEACHER_CLI"
    std::int64_t createdAt = 0;
    std::int64_t lastActiveAt = 0;
    std::int64_t expiresAt = 0;
    bool isRevoked = false;
};

class SessionRepository {
public:
    explicit SessionRepository(const DatabaseManager& dbManager);

    bool createSession(const SessionRecord& session, std::string& errorOut) const;
    std::optional<SessionRecord> findValidByToken(const std::string& token, std::int64_t nowUtc) const;
    std::optional<SessionRecord> findByToken(const std::string& token) const;
    bool touchLastActive(const std::string& token, std::int64_t nowUtc) const;
    bool revokeToken(const std::string& token) const;
    bool revokeAllForUser(const std::string& userId) const;
    bool revokeAllExceptToken(const std::string& userId, const std::string& keepToken) const;

private:
    const DatabaseManager& dbManager_;
};

} // namespace codearena::db
