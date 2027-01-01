#include "server/handlers/UserHandler.hpp"

#include "common/ProtocolTypes.hpp"

#include <optional>
#include <string>
#include <vector>

namespace codearena::server {

namespace {

std::string getStringField(const nlohmann::json& obj, const char* key, const std::string& fallback = "") {
    if (obj.is_object() && obj.contains(key) && obj[key].is_string()) {
        return obj[key].get<std::string>();
    }
    return fallback;
}

std::optional<std::string> getOptionalStringField(const nlohmann::json& obj, const char* key) {
    if (obj.is_object() && obj.contains(key) && obj[key].is_string()) {
        return obj[key].get<std::string>();
    }
    return std::nullopt;
}

} // namespace

UserHandler::UserHandler(const UserService& userService, const AuthMiddleware& authMiddleware)
    : userService_(userService), authMiddleware_(authMiddleware) {}

void UserHandler::registerRoutes(RequestRouter& router) const {
    const std::vector<std::string> kStaffRoles = {"INSTRUCTOR", "ADMIN"};

    router.registerAction(
        protocol::Action::kUserGetProfile,
        authMiddleware_.protect(
            {},
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return userService_.getProfile(auth).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kUserUpdateProfile,
        authMiddleware_.protect(
            {},
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return userService_.updateProfile(
                    auth,
                    getStringField(req.payload, "fullName"),
                    getOptionalStringField(req.payload, "department")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kUserChangePassword,
        authMiddleware_.protect(
            {},
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return userService_.changePassword(
                    auth,
                    getStringField(req.payload, "currentPassword"),
                    getStringField(req.payload, "newPassword")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kUserList,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return userService_.listUsers(
                    auth,
                    getStringField(req.payload, "roleFilter", "ALL"),
                    getStringField(req.payload, "statusFilter", "ALL"),
                    getStringField(req.payload, "search", "")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kUserCreate,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return userService_.createUser(
                    auth,
                    getStringField(req.payload, "username"),
                    getStringField(req.payload, "fullName"),
                    getStringField(req.payload, "role", "STUDENT"),
                    getStringField(req.payload, "studentId"),
                    getStringField(req.payload, "department"),
                    getStringField(req.payload, "password")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kUserSetStatus,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return userService_.setUserStatus(
                    auth,
                    getStringField(req.payload, "userId"),
                    getStringField(req.payload, "status")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kUserResetPassword,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return userService_.resetUserPassword(
                    auth,
                    getStringField(req.payload, "userId"),
                    getStringField(req.payload, "newPassword")).toResponse(req.requestId);
            }));
}

} // namespace codearena::server
