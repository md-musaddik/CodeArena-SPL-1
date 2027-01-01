#pragma once

#include "common/Packet.hpp"
#include "platform/PlatformDefs.hpp"

#include <cstdint>
#include <optional>
#include <string>

namespace codearena::network {

class TCPClient {
public:
    TCPClient(std::string host, std::uint16_t port);
    ~TCPClient();

    TCPClient(const TCPClient&) = delete;
    TCPClient& operator=(const TCPClient&) = delete;

    bool connectToServer(std::string& errorOut);
    void disconnect();
    bool isConnected() const noexcept { return socket_ != platform::kInvalidSocket; }

    std::optional<protocol::ResponsePacket> sendRequest(
        const protocol::RequestPacket& request,
        std::string& errorOut);

    const std::string& host() const noexcept { return host_; }
    std::uint16_t port() const noexcept { return port_; }

private:
    std::string host_;
    std::uint16_t port_;
    platform::SocketHandle socket_ = platform::kInvalidSocket;
};

} // namespace codearena::network
