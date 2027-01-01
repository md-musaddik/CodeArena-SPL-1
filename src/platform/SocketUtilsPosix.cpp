#include "platform/SocketUtils.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <csignal>
#include <cstring>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

namespace codearena::platform {

namespace {
int toFd(SocketHandle handle) {
    return static_cast<int>(handle);
}
} // namespace

SocketInitializer::SocketInitializer() {
    std::signal(SIGPIPE, SIG_IGN);
    initialized_ = true;
}

SocketInitializer::~SocketInitializer() = default;

SocketHandle connectTcp(const std::string& host, std::uint16_t port, std::string& errorOut) {
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    addrinfo* result = nullptr;
    const std::string portStr = std::to_string(port);
    const int rc = ::getaddrinfo(host.c_str(), portStr.c_str(), &hints, &result);
    if (rc != 0 || result == nullptr) {
        errorOut = std::string("getaddrinfo failed: ") + ::gai_strerror(rc);
        return kInvalidSocket;
    }

    SocketHandle connected = kInvalidSocket;
    for (addrinfo* rp = result; rp != nullptr; rp = rp->ai_next) {
        const int fd = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd < 0) {
            continue;
        }
        if (::connect(fd, rp->ai_addr, rp->ai_addrlen) == 0) {
            connected = static_cast<SocketHandle>(fd);
            break;
        }
        errorOut = getLastSocketErrorString();
        ::close(fd);
    }

    ::freeaddrinfo(result);
    if (connected == kInvalidSocket && errorOut.empty()) {
        errorOut = "Unable to connect to " + host + ":" + portStr;
    }
    return connected;
}

SocketHandle bindAndListen(const std::string& host, std::uint16_t port, int backlog, std::string& errorOut) {
    const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        errorOut = "socket() failed: " + getLastSocketErrorString();
        return kInvalidSocket;
    }

    int opt = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    if (host.empty() || host == "0.0.0.0") {
        addr.sin_addr.s_addr = INADDR_ANY;
    } else if (::inet_pton(AF_INET, host.c_str(), &addr.sin_addr) <= 0) {
        errorOut = "Invalid bind IPv4 address: " + host;
        ::close(fd);
        return kInvalidSocket;
    }

    if (::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        errorOut = "bind() failed: " + getLastSocketErrorString();
        ::close(fd);
        return kInvalidSocket;
    }

    if (::listen(fd, backlog) < 0) {
        errorOut = "listen() failed: " + getLastSocketErrorString();
        ::close(fd);
        return kInvalidSocket;
    }

    return static_cast<SocketHandle>(fd);
}

std::uint16_t getBoundPort(SocketHandle listenSock) {
    if (listenSock == kInvalidSocket) {
        return 0;
    }
    sockaddr_in addr{};
    socklen_t len = sizeof(addr);
    if (::getsockname(toFd(listenSock), reinterpret_cast<sockaddr*>(&addr), &len) == 0) {
        return ntohs(addr.sin_port);
    }
    return 0;
}

SocketHandle acceptClient(SocketHandle listenSock, std::string& peerIpOut) {
    sockaddr_in clientAddr{};
    socklen_t addrLen = sizeof(clientAddr);
    const int clientFd = ::accept(toFd(listenSock), reinterpret_cast<sockaddr*>(&clientAddr), &addrLen);
    if (clientFd < 0) {
        return kInvalidSocket;
    }
    char ipBuf[INET_ADDRSTRLEN] = {};
    if (::inet_ntop(AF_INET, &clientAddr.sin_addr, ipBuf, sizeof(ipBuf)) != nullptr) {
        peerIpOut = ipBuf;
    } else {
        peerIpOut = "unknown";
    }
    return static_cast<SocketHandle>(clientFd);
}

bool sendAll(SocketHandle sock, const void* data, std::size_t length) {
    const auto* bytes = static_cast<const std::uint8_t*>(data);
    std::size_t totalSent = 0;
    while (totalSent < length) {
        const ssize_t n = ::send(toFd(sock), bytes + totalSent, length - totalSent, 0);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        if (n == 0) {
            return false;
        }
        totalSent += static_cast<std::size_t>(n);
    }
    return true;
}

bool recvAll(SocketHandle sock, void* buffer, std::size_t length) {
    auto* bytes = static_cast<std::uint8_t*>(buffer);
    std::size_t totalRead = 0;
    while (totalRead < length) {
        const ssize_t n = ::recv(toFd(sock), bytes + totalRead, length - totalRead, 0);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        if (n == 0) {
            return false; // Peer closed connection
        }
        totalRead += static_cast<std::size_t>(n);
    }
    return true;
}

void shutdownSocket(SocketHandle sock) {
    if (sock != kInvalidSocket) {
        ::shutdown(toFd(sock), SHUT_RDWR);
    }
}

void closeSocket(SocketHandle sock) {
    if (sock != kInvalidSocket) {
        ::close(toFd(sock));
    }
}

std::string getLastSocketErrorString() {
    return std::strerror(errno);
}

} // namespace codearena::platform
