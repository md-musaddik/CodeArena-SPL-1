#include "common/models/User.hpp"

namespace codearena::models {

std::string userRoleToString(UserRole role) {
    switch (role) {
        case UserRole::Student:
            return "STUDENT";
        case UserRole::Instructor:
            return "INSTRUCTOR";
        case UserRole::Admin:
            return "ADMIN";
    }
    return "STUDENT";
}

std::optional<UserRole> userRoleFromString(const std::string& value) {
    if (value == "STUDENT") {
        return UserRole::Student;
    }
    if (value == "INSTRUCTOR") {
        return UserRole::Instructor;
    }
    if (value == "ADMIN") {
        return UserRole::Admin;
    }
    return std::nullopt;
}

std::string userStatusToString(UserStatus status) {
    switch (status) {
        case UserStatus::Active:
            return "ACTIVE";
        case UserStatus::Suspended:
            return "SUSPENDED";
    }
    return "ACTIVE";
}

std::optional<UserStatus> userStatusFromString(const std::string& value) {
    if (value == "ACTIVE") {
        return UserStatus::Active;
    }
    if (value == "SUSPENDED") {
        return UserStatus::Suspended;
    }
    return std::nullopt;
}

nlohmann::json User::toJson(bool includeContestLists) const {
    nlohmann::json result{
        {"userId", userId},
        {"username", username},
        {"fullName", fullName},
        {"role", userRoleToString(role)},
        {"studentId", studentId},
        {"department", department},
        {"status", userStatusToString(status)},
        {"createdAt", createdAt},
        {"updatedAt", updatedAt}
    };

    if (includeContestLists) {
        result["enrolledContests"] = enrolledContests;
        result["managedContests"] = managedContests;
    }

    return result;
}

User User::fromJson(const nlohmann::json& j) {
    User user;
    user.userId = j.value("userId", "");
    user.username = j.value("username", "");
    user.fullName = j.value("fullName", "");
    if (j.contains("role") && j["role"].is_string()) {
        user.role = userRoleFromString(j["role"].get<std::string>()).value_or(UserRole::Student);
    }
    user.studentId = j.value("studentId", "");
    user.department = j.value("department", "");
    if (j.contains("status") && j["status"].is_string()) {
        user.status = userStatusFromString(j["status"].get<std::string>()).value_or(UserStatus::Active);
    }
    if (j.contains("enrolledContests") && j["enrolledContests"].is_array()) {
        for (const auto& item : j["enrolledContests"]) {
            if (item.is_string()) {
                user.enrolledContests.push_back(item.get<std::string>());
            }
        }
    }
    if (j.contains("managedContests") && j["managedContests"].is_array()) {
        for (const auto& item : j["managedContests"]) {
            if (item.is_string()) {
                user.managedContests.push_back(item.get<std::string>());
            }
        }
    }
    user.createdAt = j.value("createdAt", std::int64_t{0});
    user.updatedAt = j.value("updatedAt", std::int64_t{0});
    return user;
}

} // namespace codearena::models
