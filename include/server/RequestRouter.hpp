#pragma once

#include "common/Packet.hpp"

#include <functional>
#include <string>
#include <unordered_map>

namespace codearena::server {

using ActionHandlerFn = std::function<protocol::ResponsePacket(
    const protocol::RequestPacket& request,
    const std::string& peerIp)>;

class RequestRouter {
public:
    void registerAction(const std::string& actionName, ActionHandlerFn handler);

    protocol::ResponsePacket dispatch(
        const protocol::RequestPacket& request,
        const std::string& peerIp) const;

private:
    std::unordered_map<std::string, ActionHandlerFn> routes_;
};

} // namespace codearena::server
