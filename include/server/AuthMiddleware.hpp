#pragma once

#include "common/Packet.hpp"
#include "database/SessionRepository.hpp"
#include "database/UserRepository.hpp"
#include "server/RequestRouter.hpp"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace codearena::server {

struct AuthContext {
    std::string token;
    db::UserRecord user;
    db::SessionRecord session;
};

struct AuthCheckResult {
    std::optional<AuthContext> context;
    std::optional<protocol::ResponsePacket> errorResponse;

    bool isAuthorized() const noexcept { return context.has_value(); }
};

using AuthenticatedHandlerFn = std::function<protocol::ResponsePacket(
    const protocol::RequestPacket& request,
    const AuthContext& auth,
    const std::string& peerIp)>;

class AuthMiddleware {
public:
    AuthMiddleware(
        const db::SessionRepository& sessionRepo,
        const db::UserRepository& userRepo);

    // Validates token, non-expired/non-revoked session, ACTIVE user status, and optional RBAC role list.
    // Empty allowedRoles means ANY authenticated active role is permitted.
    AuthCheckResult authenticate(
        const protocol::RequestPacket& request,
        const std::vector<std::string>& allowedRoles = {}) const;

    // Wraps a protected handler with automatic authentication and RBAC checks for RequestRouter.
    ActionHandlerFn protect(
        std::vector<std::string> allowedRoles,
        AuthenticatedHandlerFn handler) const;

private:
    const db::SessionRepository& sessionRepo_;
    const db::UserRepository& userRepo_;
};

} // namespace codearena::server
