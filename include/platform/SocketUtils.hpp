#pragma once

#include "platform/PlatformDefs.hpp"

#include <cstddef>
#include <cstdint>
#include <string>

namespace codearena::platform {

// RAII network runtime guard: invokes WSAStartup/WSACleanup on Windows
// and ignores SIGPIPE on POSIX so abrupt client disconnects never kill the server.
class SocketInitializer {
public:
    SocketInitializer();
    ~SocketInitializer();

    SocketInitializer(const SocketInitializer&) = delete;
    SocketInitializer& operator=(const SocketInitializer&) = delete;

    bool isInitialized() const noexcept { return initialized_; }

private:
    bool initialized_ = false;
};

SocketHandle connectTcp(const std::string& host, std::uint16_t port, std::string& errorOut);
SocketHandle bindAndListen(const std::string& host, std::uint16_t port, int backlog, std::string& errorOut);
std::uint16_t getBoundPort(SocketHandle listenSock);
SocketHandle acceptClient(SocketHandle listenSock, std::string& peerIpOut);

bool sendAll(SocketHandle sock, const void* data, std::size_t length);
bool recvAll(SocketHandle sock, void* buffer, std::size_t length);

void shutdownSocket(SocketHandle sock);
void closeSocket(SocketHandle sock);
std::string getLastSocketErrorString();

} // namespace codearena::platform
