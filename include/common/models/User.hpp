#pragma once

#include <cstdint>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

namespace codearena::models {

enum class UserRole {
    Student,
    Instructor,
    Admin
};

enum class UserStatus {
    Active,
    Suspended
};

std::string userRoleToString(UserRole role);
std::optional<UserRole> userRoleFromString(const std::string& value);

std::string userStatusToString(UserStatus status);
std::optional<UserStatus> userStatusFromString(const std::string& value);

struct User {
    std::string userId;
    std::string username;
    std::string fullName;
    UserRole role = UserRole::Student;
    std::string studentId;
    std::string department;
    UserStatus status = UserStatus::Active;
    std::vector<std::string> enrolledContests;
    std::vector<std::string> managedContests;
    std::int64_t createdAt = 0;
    std::int64_t updatedAt = 0;

    // Never serializes passwordHash or passwordSalt.
    nlohmann::json toJson(bool includeContestLists = false) const;
    static User fromJson(const nlohmann::json& j);
};

} // namespace codearena::models
