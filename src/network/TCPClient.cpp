#include "network/TCPClient.hpp"

#include "common/ProtocolCodec.hpp"
#include "platform/SocketUtils.hpp"

namespace codearena::network {

TCPClient::TCPClient(std::string host, std::uint16_t port)
    : host_(std::move(host)), port_(port) {}

TCPClient::~TCPClient() {
    disconnect();
}

bool TCPClient::connectToServer(std::string& errorOut) {
    disconnect();
    socket_ = platform::connectTcp(host_, port_, errorOut);
    return socket_ != platform::kInvalidSocket;
}

void TCPClient::disconnect() {
    if (socket_ != platform::kInvalidSocket) {
        platform::shutdownSocket(socket_);
        platform::closeSocket(socket_);
        socket_ = platform::kInvalidSocket;
    }
}

std::optional<protocol::ResponsePacket> TCPClient::sendRequest(
    const protocol::RequestPacket& request,
    std::string& errorOut) {
    if (!isConnected()) {
        errorOut = "Not connected to server";
        return std::nullopt;
    }

    if (!protocol::ProtocolCodec::sendJson(socket_, request.toJson(), errorOut)) {
        disconnect();
        return std::nullopt;
    }

    auto rawResp = protocol::ProtocolCodec::recvJson(socket_, errorOut);
    if (!rawResp.has_value()) {
        disconnect();
        return std::nullopt;
    }

    return protocol::ResponsePacket::fromJson(*rawResp);
}

} // namespace codearena::network
