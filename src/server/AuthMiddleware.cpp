#include "server/AuthMiddleware.hpp"

#include "common/TimeUtils.hpp"

#include <algorithm>
#include <utility>

namespace codearena::server {

AuthMiddleware::AuthMiddleware(
    const db::SessionRepository& sessionRepo,
    const db::UserRepository& userRepo)
    : sessionRepo_(sessionRepo), userRepo_(userRepo) {}

AuthCheckResult AuthMiddleware::authenticate(
    const protocol::RequestPacket& request,
    const std::vector<std::string>& allowedRoles) const {
    AuthCheckResult result;

    if (request.token.empty()) {
        result.errorResponse = protocol::ResponsePacket::failure(
            request.requestId,
            protocol::StatusCode::Unauthorized,
            "Authentication token is required");
        return result;
    }

    const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
    auto sessionOpt = sessionRepo_.findValidByToken(request.token, nowUtc);
    if (!sessionOpt.has_value()) {
        result.errorResponse = protocol::ResponsePacket::failure(
            request.requestId,
            protocol::StatusCode::Unauthorized,
            "Invalid, expired, or revoked session token");
        return result;
    }

    auto userOpt = userRepo_.findByUserId(sessionOpt->userId);
    if (!userOpt.has_value()) {
        sessionRepo_.revokeToken(request.token);
        result.errorResponse = protocol::ResponsePacket::failure(
            request.requestId,
            protocol::StatusCode::Unauthorized,
            "Associated user account no longer exists");
        return result;
    }

    if (userOpt->status != "ACTIVE") {
        sessionRepo_.revokeAllForUser(userOpt->userId);
        result.errorResponse = protocol::ResponsePacket::failure(
            request.requestId,
            protocol::StatusCode::Forbidden,
            "Account is suspended");
        return result;
    }

    if (!allowedRoles.empty()) {
        const bool roleAllowed = std::find(
            allowedRoles.begin(), allowedRoles.end(), userOpt->role) != allowedRoles.end();
        if (!roleAllowed) {
            result.errorResponse = protocol::ResponsePacket::failure(
                request.requestId,
                protocol::StatusCode::Forbidden,
                "Insufficient role permissions for action: " + request.action);
            return result;
        }
    }

    sessionRepo_.touchLastActive(request.token, nowUtc);

    AuthContext ctx;
    ctx.token = request.token;
    ctx.user = std::move(*userOpt);
    ctx.session = std::move(*sessionOpt);
    result.context = std::move(ctx);
    return result;
}

ActionHandlerFn AuthMiddleware::protect(
    std::vector<std::string> allowedRoles,
    AuthenticatedHandlerFn handler) const {
    return [this, roles = std::move(allowedRoles), fn = std::move(handler)](
               const protocol::RequestPacket& req,
               const std::string& peerIp) -> protocol::ResponsePacket {
        AuthCheckResult check = authenticate(req, roles);
        if (!check.isAuthorized()) {
            return *check.errorResponse;
        }
        return fn(req, *check.context, peerIp);
    };
}

} // namespace codearena::server
