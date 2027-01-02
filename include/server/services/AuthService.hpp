#pragma once

#include "common/EnvConfig.hpp"
#include "database/ActivityLogRepository.hpp"
#include "database/SessionRepository.hpp"
#include "database/UserRepository.hpp"
#include "server/AuthMiddleware.hpp"
#include "server/services/ServiceResult.hpp"

#include <string>

namespace codearena::server {

class AuthService {
public:
    AuthService(
        const ServerConfig& config,
        const db::UserRepository& userRepo,
        const db::SessionRepository& sessionRepo,
        const db::ActivityLogRepository& activityRepo);

    ServiceResult registerStudent(
        const std::string& username,
        const std::string& fullName,
        const std::string& studentId,
        const std::string& password) const;

    ServiceResult registerTeacher(
        const std::string& username,
        const std::string& fullName,
        const std::string& department,
        const std::string& password,
        const std::string& inviteCode) const;

    ServiceResult login(
        const std::string& username,
        const std::string& password,
        const std::string& clientType,
        const std::string& peerIp) const;

    ServiceResult logout(const AuthContext& auth) const;

    ServiceResult validateSession(const AuthContext& auth) const;

private:
    const ServerConfig& config_;
    const db::UserRepository& userRepo_;
    const db::SessionRepository& sessionRepo_;
    const db::ActivityLogRepository& activityRepo_;
};

} // namespace codearena::server
