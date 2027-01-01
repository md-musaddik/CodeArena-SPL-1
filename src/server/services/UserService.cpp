#include "server/services/UserService.hpp"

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

UserService::UserService(
    const db::UserRepository& userRepo,
    const db::SessionRepository& sessionRepo,
    const db::ActivityLogRepository& activityRepo)
    : userRepo_(userRepo),
      sessionRepo_(sessionRepo),
      activityRepo_(activityRepo) {}

ServiceResult UserService::getProfile(const AuthContext& auth) const {
    return ServiceResult::ok(
        "Profile retrieved",
        nlohmann::json{{"user", auth.user.toPublicJson(true)}});
}

ServiceResult UserService::updateProfile(
    const AuthContext& auth,
    const std::string& rawFullName,
    const std::optional<std::string>& rawDepartment) const {
    const std::string fullName = trim(rawFullName);
    if (!isValidFullName(fullName)) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid fullName: must be 2-100 characters");
    }

    // Per docs/PROTOCOL.md: department is ignored for students.
    std::optional<std::string> deptToStore;
    if (auth.user.role != "STUDENT" && rawDepartment.has_value()) {
        const std::string dept = trim(*rawDepartment);
        if (!isValidDepartment(dept)) {
            return ServiceResult::failure(
                protocol::StatusCode::BadRequest,
                "Invalid department: must be 2-64 characters");
        }
        deptToStore = dept;
    }

    std::string dbErr;
    if (!userRepo_.updateProfile(
            auth.user.userId, fullName, deptToStore, TimeUtils::nowUtcEpoch(), dbErr)) {
        return ServiceResult::failure(protocol::StatusCode::InternalError, dbErr);
    }

    auto refreshed = userRepo_.findByUserId(auth.user.userId);
    if (!refreshed.has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "User not found");
    }

    return ServiceResult::ok(
        "Profile updated successfully",
        nlohmann::json{{"user", refreshed->toPublicJson(true)}});
}

ServiceResult UserService::changePassword(
    const AuthContext& auth,
    const std::string& currentPassword,
    const std::string& newPassword) const {
    if (currentPassword.empty() || newPassword.empty()) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "currentPassword and newPassword are required");
    }
    if (!PasswordHasher::verifyPassword(
            currentPassword, auth.user.passwordSalt, auth.user.passwordHash)) {
        return ServiceResult::failure(
            protocol::StatusCode::Unauthorized,
            "Current password is incorrect");
    }
    if (!isValidPassword(newPassword)) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid newPassword: must be 8-128 characters");
    }

    const std::string newSalt = PasswordHasher::generateSaltHex();
    const std::string newHash = PasswordHasher::hashPasswordPbkdf2(newPassword, newSalt);

    std::string dbErr;
    if (!userRepo_.updatePassword(
            auth.user.userId, newHash, newSalt, TimeUtils::nowUtcEpoch(), dbErr)) {
        return ServiceResult::failure(protocol::StatusCode::InternalError, dbErr);
    }

    sessionRepo_.revokeAllExceptToken(auth.user.userId, auth.token);
    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "ADMIN_ACTION",
        "Changed own account password");

    return ServiceResult::ok(
        "Password changed successfully",
        nlohmann::json{{"changed", true}});
}

ServiceResult UserService::listUsers(
    const AuthContext& /*auth*/,
    const std::string& roleFilter,
    const std::string& statusFilter,
    const std::string& search) const {
    const std::string rf = roleFilter.empty() ? "ALL" : roleFilter;
    const std::string sf = statusFilter.empty() ? "ALL" : statusFilter;

    if (rf != "ALL" && rf != "STUDENT" && rf != "INSTRUCTOR" && rf != "ADMIN") {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid roleFilter: must be ALL, STUDENT, INSTRUCTOR, or ADMIN");
    }
    if (sf != "ALL" && sf != "ACTIVE" && sf != "SUSPENDED") {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid statusFilter: must be ALL, ACTIVE, or SUSPENDED");
    }

    const auto users = userRepo_.listUsers(rf, sf, trim(search));
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& u : users) {
        arr.push_back(u.toPublicJson(false));
    }

    return ServiceResult::ok(
        "Users retrieved",
        nlohmann::json{{"users", std::move(arr)}});
}

ServiceResult UserService::createUser(
    const AuthContext& auth,
    const std::string& rawUsername,
    const std::string& rawFullName,
    const std::string& role,
    const std::string& rawStudentId,
    const std::string& rawDepartment,
    const std::string& password) const {
    if (role != "STUDENT" && role != "INSTRUCTOR") {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Allowed roles for USER_CREATE are STUDENT (Instructor/Admin) or INSTRUCTOR (Admin only)");
    }
    if (auth.user.role == "INSTRUCTOR" && role != "STUDENT") {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Instructors may only create STUDENT accounts");
    }

    const std::string username = normalizeUsername(rawUsername);
    const std::string fullName = trim(rawFullName);
    const std::string studentId = trim(rawStudentId);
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
    if (!isValidPassword(password)) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid password: must be 8-128 characters");
    }
    if (role == "STUDENT" && !isValidStudentId(studentId)) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid studentId: required for STUDENT (4-32 chars)");
    }
    if (role == "INSTRUCTOR" && !isValidDepartment(department)) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid department: required for INSTRUCTOR (2-64 chars)");
    }

    if (userRepo_.findByUsername(username).has_value()) {
        return ServiceResult::failure(protocol::StatusCode::Conflict, "Username already exists");
    }
    if (role == "STUDENT" && userRepo_.findByStudentId(studentId).has_value()) {
        return ServiceResult::failure(protocol::StatusCode::Conflict, "Student ID already exists");
    }

    const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
    db::UserRecord record;
    record.userId = IdGenerator::generate("USR");
    record.username = username;
    record.fullName = fullName;
    record.role = role;
    record.studentId = (role == "STUDENT") ? studentId : "";
    record.department = (role == "INSTRUCTOR") ? department : "";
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

    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "ADMIN_ACTION",
        "Created " + role + " account " + record.username + " (" + record.userId + ")");

    return ServiceResult::created(
        "User created successfully",
        nlohmann::json{{"user", record.toPublicJson(false)}});
}

ServiceResult UserService::setUserStatus(
    const AuthContext& auth,
    const std::string& targetUserId,
    const std::string& newStatus) const {
    if (targetUserId.empty()) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, "userId is required");
    }
    if (newStatus != "ACTIVE" && newStatus != "SUSPENDED") {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid status: must be ACTIVE or SUSPENDED");
    }
    if (targetUserId == auth.user.userId) {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Cannot modify your own account status");
    }

    auto targetOpt = userRepo_.findByUserId(targetUserId);
    if (!targetOpt.has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Target user not found");
    }

    if (auth.user.role == "INSTRUCTOR" && targetOpt->role != "STUDENT") {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Instructors may only update status of STUDENT accounts");
    }

    std::string dbErr;
    if (!userRepo_.updateStatus(targetUserId, newStatus, TimeUtils::nowUtcEpoch(), dbErr)) {
        return ServiceResult::failure(protocol::StatusCode::InternalError, dbErr);
    }

    bool sessionsRevoked = false;
    if (newStatus == "SUSPENDED") {
        sessionsRevoked = sessionRepo_.revokeAllForUser(targetUserId);
    }

    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "ADMIN_ACTION",
        "Set status of " + targetOpt->username + " (" + targetUserId + ") to " + newStatus);

    return ServiceResult::ok(
        "User status updated to " + newStatus,
        nlohmann::json{
            {"userId", targetUserId},
            {"status", newStatus},
            {"sessionsRevoked", sessionsRevoked}
        });
}

ServiceResult UserService::resetUserPassword(
    const AuthContext& auth,
    const std::string& targetUserId,
    const std::string& newPassword) const {
    if (targetUserId.empty()) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, "userId is required");
    }
    if (!isValidPassword(newPassword)) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid newPassword: must be 8-128 characters");
    }

    auto targetOpt = userRepo_.findByUserId(targetUserId);
    if (!targetOpt.has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Target user not found");
    }

    if (auth.user.role == "INSTRUCTOR" && targetOpt->role != "STUDENT") {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Instructors may only reset passwords of STUDENT accounts");
    }

    const std::string newSalt = PasswordHasher::generateSaltHex();
    const std::string newHash = PasswordHasher::hashPasswordPbkdf2(newPassword, newSalt);

    std::string dbErr;
    if (!userRepo_.updatePassword(targetUserId, newHash, newSalt, TimeUtils::nowUtcEpoch(), dbErr)) {
        return ServiceResult::failure(protocol::StatusCode::InternalError, dbErr);
    }

    sessionRepo_.revokeAllForUser(targetUserId);
    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "ADMIN_ACTION",
        "Reset password for " + targetOpt->username + " (" + targetUserId + ")");

    return ServiceResult::ok(
        "Password reset successfully",
        nlohmann::json{{"userId", targetUserId}, {"reset", true}});
}

} // namespace codearena::server
