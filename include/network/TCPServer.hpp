#pragma once

#include "common/Packet.hpp"
#include "platform/PlatformDefs.hpp"

#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace codearena::network {

using RequestCallback = std::function<protocol::ResponsePacket(
    const protocol::RequestPacket& request,
    const std::string& peerIp)>;

using DisconnectCallback = std::function<void(const std::string& lastToken, const std::string& peerIp)>;

class TCPServer {
public:
    TCPServer(std::string bindHost, std::uint16_t listenPort);
    ~TCPServer();

    TCPServer(const TCPServer&) = delete;
    TCPServer& operator=(const TCPServer&) = delete;

    void setRequestHandler(RequestCallback handler);
    void setDisconnectHandler(DisconnectCallback handler);

    bool bindAndStart(std::string& errorOut);
    void runAcceptLoop();
    void stop();

    bool isRunning() const noexcept { return running_.load(); }
    std::uint16_t boundPort() const noexcept { return boundPort_; }

private:
    void handleClientConnection(platform::SocketHandle clientSock, std::string peerIp);

    std::string bindHost_;
    std::uint16_t listenPort_;
    std::uint16_t boundPort_ = 0;

    platform::SocketHandle listenSocket_ = platform::kInvalidSocket;
    std::atomic<bool> running_{false};

    RequestCallback requestHandler_;
    DisconnectCallback disconnectHandler_;

    std::mutex threadsMutex_;
    std::vector<std::thread> workerThreads_;
};

} // namespace codearena::network
