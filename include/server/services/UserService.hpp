#pragma once

#include "database/ActivityLogRepository.hpp"
#include "database/SessionRepository.hpp"
#include "database/UserRepository.hpp"
#include "server/AuthMiddleware.hpp"
#include "server/services/ServiceResult.hpp"

#include <optional>
#include <string>

namespace codearena::server {

class UserService {
public:
    UserService(
        const db::UserRepository& userRepo,
        const db::SessionRepository& sessionRepo,
        const db::ActivityLogRepository& activityRepo);

    ServiceResult getProfile(const AuthContext& auth) const;

    ServiceResult updateProfile(
        const AuthContext& auth,
        const std::string& fullName,
        const std::optional<std::string>& department) const;

    ServiceResult changePassword(
        const AuthContext& auth,
        const std::string& currentPassword,
        const std::string& newPassword) const;

    ServiceResult listUsers(
        const AuthContext& auth,
        const std::string& roleFilter,
        const std::string& statusFilter,
        const std::string& search) const;

    ServiceResult createUser(
        const AuthContext& auth,
        const std::string& username,
        const std::string& fullName,
        const std::string& role,
        const std::string& studentId,
        const std::string& department,
        const std::string& password) const;

    ServiceResult setUserStatus(
        const AuthContext& auth,
        const std::string& targetUserId,
        const std::string& newStatus) const;

    ServiceResult resetUserPassword(
        const AuthContext& auth,
        const std::string& targetUserId,
        const std::string& newPassword) const;

private:
    const db::UserRepository& userRepo_;
    const db::SessionRepository& sessionRepo_;
    const db::ActivityLogRepository& activityRepo_;
};

} // namespace codearena::server
