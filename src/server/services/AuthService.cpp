#include "server/services/AuthService.hpp"

#include "common/IdGenerator.hpp"
#include "common/TimeUtils.hpp"
#include "server/PasswordHasher.hpp"

#include <algorithm>
#include <cctype>
#include <regex>

namespace codearena::server {

namespace {

std::string trim(const std::string& input) {
    const std::size_t start = input.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    const std::size_t end = input.find_last_not_of(" \t\r\n");
    return input.substr(start, end - start + 1);
}

std::string normalizeUsername(const std::string& raw) {
    std::string s = trim(raw);
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

bool isValidUsername(const std::string& username) {
    static const std::regex kPattern("^[a-z0-9_]{3,32}$");
    return std::regex_match(username, kPattern);
}

bool isValidStudentId(const std::string& studentId) {
    static const std::regex kPattern("^[A-Za-z0-9_-]{4,32}$");
    return std::regex_match(studentId, kPattern);
}

bool isValidFullName(const std::string& fullName) {
    return fullName.size() >= 2 && fullName.size() <= 100;
}

bool isValidDepartment(const std::string& department) {
    return department.size() >= 2 && department.size() <= 64;
}

bool isValidPassword(const std::string& password) {
    return password.size() >= 8 && password.size() <= 128;
}

} // namespace

AuthService::AuthService(
    const ServerConfig& config,
    const db::UserRepository& userRepo,
    const db::SessionRepository& sessionRepo,
    const db::ActivityLogRepository& activityRepo)
    : config_(config),
      userRepo_(userRepo),
      sessionRepo_(sessionRepo),
      activityRepo_(activityRepo) {}

ServiceResult AuthService::registerStudent(
    const std::string& rawUsername,
    const std::string& rawFullName,
    const std::string& rawStudentId,
    const std::string& password) const {
    const std::string username = normalizeUsername(rawUsername);
    const std::string fullName = trim(rawFullName);
    const std::string studentId = trim(rawStudentId);

    if (!isValidUsername(username)) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid username: must be 3-32 lowercase alphanumeric or underscore characters");
    }
    if (!isValidFullName(fullName)) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid fullName: must be 2-100 characters");
    }
    if (!isValidStudentId(studentId)) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid studentId: must be 4-32 alphanumeric, hyphen, or underscore characters");
    }
    if (!isValidPassword(password)) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid password: must be 8-128 characters");
    }

    if (userRepo_.findByUsername(username).has_value()) {
        return ServiceResult::failure(
            protocol::StatusCode::Conflict,
            "Username is already taken");
    }
    if (userRepo_.findByStudentId(studentId).has_value()) {
        return ServiceResult::failure(
            protocol::StatusCode::Conflict,
            "Student ID is already registered");
    }

    const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
    db::UserRecord record;
    record.userId = IdGenerator::generate("USR");
    record.username = username;
    record.fullName = fullName;
    record.role = "STUDENT";
    record.studentId = studentId;
    record.department = "";
    record.passwordSalt = PasswordHasher::generateSaltHex();
    record.passwordHash = PasswordHasher::hashPasswordPbkdf2(password, record.passwordSalt);
    record.status = "ACTIVE";
    record.createdAt = nowUtc;
    record.updatedAt = nowUtc;

    std::string dbErr;
    bool isDup = false;
    if (!userRepo_.insert(record, dbErr, isDup)) {
        if (isDup) {
            return ServiceResult::failure(protocol::StatusCode::Conflict, dbErr);
        }
        return ServiceResult::failure(protocol::StatusCode::InternalError, dbErr);
    }

    return ServiceResult::created(
        "Student registered successfully",
        nlohmann::json{{"user", record.toPublicJson(false)}});
}

ServiceResult AuthService::registerTeacher(
    const std::string& rawUsername,
    const std::string& rawFullName,
    const std::string& rawDepartment,
    const std::string& password,
    const std::string& inviteCode) const {
    if (config_.teacherInviteCode.empty() ||
        !PasswordHasher::constantTimeEquals(inviteCode, config_.teacherInviteCode)) {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Invalid teacher invite code");
    }

    const std::string username = normalizeUsername(rawUsername);
    const std::string fullName = trim(rawFullName);
    const std::string department = trim(rawDepartment);

    if (!isValidUsername(username)) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid username: must be 3-32 lowercase alphanumeric or underscore characters");
    }
    if (!isValidFullName(fullName)) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid fullName: must be 2-100 characters");
    }
    if (!isValidDepartment(department)) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid department: must be 2-64 characters");
    }
    if (!isValidPassword(password)) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid password: must be 8-128 characters");
    }

    if (userRepo_.findByUsername(username).has_value()) {
        return ServiceResult::failure(
            protocol::StatusCode::Conflict,
            "Username is already taken");
    }

    const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
    db::UserRecord record;
    record.userId = IdGenerator::generate("USR");
    record.username = username;
    record.fullName = fullName;
    record.role = "INSTRUCTOR";
    record.studentId = "";
    record.department = department;
    record.passwordSalt = PasswordHasher::generateSaltHex();
    record.passwordHash = PasswordHasher::hashPasswordPbkdf2(password, record.passwordSalt);
    record.status = "ACTIVE";
    record.createdAt = nowUtc;
    record.updatedAt = nowUtc;

    std::string dbErr;
    bool isDup = false;
    if (!userRepo_.insert(record, dbErr, isDup)) {
        if (isDup) {
            return ServiceResult::failure(protocol::StatusCode::Conflict, dbErr);
        }
        return ServiceResult::failure(protocol::StatusCode::InternalError, dbErr);
    }

    return ServiceResult::created(
        "Instructor registered successfully",
        nlohmann::json{{"user", record.toPublicJson(false)}});
}

ServiceResult AuthService::login(
    const std::string& rawUsername,
    const std::string& password,
    const std::string& clientType,
    const std::string& peerIp) const {
    const std::string username = normalizeUsername(rawUsername);
    if (username.empty() || password.empty()) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Username and password are required");
    }
    if (clientType != "STUDENT_CLI" && clientType != "TEACHER_CLI") {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid clientType: must be STUDENT_CLI or TEACHER_CLI");
    }

    auto userOpt = userRepo_.findByUsername(username);
    if (!userOpt.has_value() ||
        !PasswordHasher::verifyPassword(password, userOpt->passwordSalt, userOpt->passwordHash)) {
        return ServiceResult::failure(
            protocol::StatusCode::Unauthorized,
            "Invalid username or password");
    }

    if (userOpt->status != "ACTIVE") {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Account is suspended");
    }

    if (clientType == "STUDENT_CLI" && userOpt->role != "STUDENT") {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Role not permitted for Student CLI");
    }
    if (clientType == "TEACHER_CLI" &&
        userOpt->role != "INSTRUCTOR" && userOpt->role != "ADMIN") {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Role not permitted for Teacher CLI");
    }

    const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
    const std::int64_t ttlSeconds = static_cast<std::int64_t>(config_.sessionTtlHours) * 3600;

    db::SessionRecord session;
    session.token = PasswordHasher::generateSessionToken();
    session.userId = userOpt->userId;
    session.role = userOpt->role;
    session.clientType = clientType;
    session.createdAt = nowUtc;
    session.lastActiveAt = nowUtc;
    session.expiresAt = nowUtc + ttlSeconds;
    session.isRevoked = false;

    std::string dbErr;
    if (!sessionRepo_.createSession(session, dbErr)) {
        return ServiceResult::failure(protocol::StatusCode::InternalError, dbErr);
    }

    activityRepo_.logBestEffort(
        userOpt->userId,
        userOpt->username,
        "LOGIN",
        "Logged in via " + clientType + " from " + peerIp);

    return ServiceResult::ok(
        "Login successful",
        nlohmann::json{
            {"token", session.token},
            {"expiresAt", session.expiresAt},
            {"user", userOpt->toPublicJson(false)}
        });
}

ServiceResult AuthService::logout(const AuthContext& auth) const {
    sessionRepo_.revokeToken(auth.token);
    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "LOGOUT",
        "Logged out cleanly");

    return ServiceResult::ok(
        "Logged out successfully",
        nlohmann::json{{"loggedOut", true}});
}

ServiceResult AuthService::validateSession(const AuthContext& auth) const {
    return ServiceResult::ok(
        "Session is valid",
        nlohmann::json{
            {"valid", true},
            {"user", auth.user.toPublicJson(false)},
            {"serverTimeUtc", TimeUtils::nowUtcEpoch()}
        });
}

} // namespace codearena::server
