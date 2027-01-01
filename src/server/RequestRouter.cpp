#include "server/RequestRouter.hpp"

#include "common/Logger.hpp"

#include <exception>

namespace codearena::server {

void RequestRouter::registerAction(const std::string& actionName, ActionHandlerFn handler) {
    routes_[actionName] = std::move(handler);
}

protocol::ResponsePacket RequestRouter::dispatch(
    const protocol::RequestPacket& request,
    const std::string& peerIp) const {
    if (request.action.empty()) {
        return protocol::ResponsePacket::failure(
            request.requestId,
            protocol::StatusCode::BadRequest,
            "Missing required field: action");
    }

    const auto it = routes_.find(request.action);
    if (it == routes_.end()) {
        return protocol::ResponsePacket::failure(
            request.requestId,
            protocol::StatusCode::NotFound,
            "Unknown or unimplemented action: " + request.action);
    }

    try {
        return it->second(request, peerIp);
    } catch (const std::exception& ex) {
        Logger::error("Unhandled exception in action '" + request.action + "': " + ex.what());
        return protocol::ResponsePacket::failure(
            request.requestId,
            protocol::StatusCode::InternalError,
            "Internal server error");
    }
}

} // namespace codearena::server
