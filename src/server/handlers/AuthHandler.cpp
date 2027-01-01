#include "server/handlers/AuthHandler.hpp"

#include "common/ProtocolTypes.hpp"

#include <string>

namespace codearena::server {

namespace {

std::string getStringField(const nlohmann::json& obj, const char* key) {
    if (obj.is_object() && obj.contains(key) && obj[key].is_string()) {
        return obj[key].get<std::string>();
    }
    return "";
}

} // namespace

AuthHandler::AuthHandler(const AuthService& authService, const AuthMiddleware& authMiddleware)
    : authService_(authService), authMiddleware_(authMiddleware) {}

void AuthHandler::registerRoutes(RequestRouter& router) const {
    router.registerAction(
        protocol::Action::kAuthRegisterStudent,
        [this](const protocol::RequestPacket& req, const std::string& /*peerIp*/) {
            const auto res = authService_.registerStudent(
                getStringField(req.payload, "username"),
                getStringField(req.payload, "fullName"),
                getStringField(req.payload, "studentId"),
                getStringField(req.payload, "password"));
            return res.toResponse(req.requestId);
        });

    router.registerAction(
        protocol::Action::kAuthRegisterTeacher,
        [this](const protocol::RequestPacket& req, const std::string& /*peerIp*/) {
            const auto res = authService_.registerTeacher(
                getStringField(req.payload, "username"),
                getStringField(req.payload, "fullName"),
                getStringField(req.payload, "department"),
                getStringField(req.payload, "password"),
                getStringField(req.payload, "inviteCode"));
            return res.toResponse(req.requestId);
        });

    router.registerAction(
        protocol::Action::kAuthLogin,
        [this](const protocol::RequestPacket& req, const std::string& peerIp) {
            const auto res = authService_.login(
                getStringField(req.payload, "username"),
                getStringField(req.payload, "password"),
                getStringField(req.payload, "clientType"),
                peerIp);
            return res.toResponse(req.requestId);
        });

    router.registerAction(
        protocol::Action::kAuthLogout,
        authMiddleware_.protect(
            {},
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return authService_.logout(auth).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kAuthValidateSession,
        authMiddleware_.protect(
            {},
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return authService_.validateSession(auth).toResponse(req.requestId);
            }));
}

} // namespace codearena::server
