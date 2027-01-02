#include "server/SeedRunner.hpp"

#include "common/IdGenerator.hpp"
#include "common/Logger.hpp"
#include "common/TimeUtils.hpp"
#include "server/PasswordHasher.hpp"

#include <algorithm>
#include <cctype>

namespace codearena::server {

namespace {

std::string normalizeUsername(std::string raw) {
    const std::size_t start = raw.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    const std::size_t end = raw.find_last_not_of(" \t\r\n");
    raw = raw.substr(start, end - start + 1);
    std::transform(raw.begin(), raw.end(), raw.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return raw;
}

} // namespace

bool SeedRunner::seedInitialAdmin(
    const ServerConfig& config,
    const db::UserRepository& userRepo,
    std::string& errorOut) {
    const std::string adminUsername = normalizeUsername(config.adminUsername);
    if (adminUsername.empty() || config.adminPassword.size() < 8) {
        errorOut = "CODEARENA_ADMIN_USERNAME must be non-empty and CODEARENA_ADMIN_PASSWORD >= 8 chars";
        return false;
    }

    if (auto existing = userRepo.findByUsername(adminUsername); existing.has_value()) {
        Logger::info(
            "Seed skipped: ADMIN account '" + existing->username +
            "' already exists (userId=" + existing->userId + ").");
        return true;
    }

    const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
    db::UserRecord admin;
    admin.userId = IdGenerator::generate("USR");
    admin.username = adminUsername;
    admin.fullName = "CodeArena Administrator";
    admin.role = "ADMIN";
    admin.studentId = "";
    admin.department = "Administration";
    admin.passwordSalt = PasswordHasher::generateSaltHex();
    admin.passwordHash = PasswordHasher::hashPasswordPbkdf2(config.adminPassword, admin.passwordSalt);
    admin.status = "ACTIVE";
    admin.createdAt = nowUtc;
    admin.updatedAt = nowUtc;

    bool isDup = false;
    if (!userRepo.insert(admin, errorOut, isDup)) {
        if (isDup) {
            Logger::info("Seed skipped: ADMIN account '" + adminUsername + "' already exists.");
            return true;
        }
        return false;
    }

    Logger::info(
        "Seeded initial ADMIN account: username='" + admin.username +
        "' userId=" + admin.userId);
    return true;
}

} // namespace codearena::server
