#include "platform/SocketUtils.hpp"

#include <winsock2.h>
#include <ws2tcpip.h>

#include <algorithm>
#include <limits>

namespace codearena::platform {

namespace {
SOCKET toWinSocket(SocketHandle handle) {
    if (handle == kInvalidSocket) {
        return INVALID_SOCKET;
    }
    return static_cast<SOCKET>(handle);
}

SocketHandle fromWinSocket(SOCKET s) {
    if (s == INVALID_SOCKET) {
        return kInvalidSocket;
    }
    return static_cast<SocketHandle>(s);
}
} // namespace

SocketInitializer::SocketInitializer() {
    WSADATA wsaData{};
    initialized_ = (::WSAStartup(MAKEWORD(2, 2), &wsaData) == 0);
}

SocketInitializer::~SocketInitializer() {
    if (initialized_) {
        ::WSACleanup();
    }
}

SocketHandle connectTcp(const std::string& host, std::uint16_t port, std::string& errorOut) {
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    addrinfo* result = nullptr;
    const std::string portStr = std::to_string(port);
    const int rc = ::getaddrinfo(host.c_str(), portStr.c_str(), &hints, &result);
    if (rc != 0 || result == nullptr) {
        errorOut = "getaddrinfo failed (code " + std::to_string(rc) + ")";
        return kInvalidSocket;
    }

    SocketHandle connected = kInvalidSocket;
    for (addrinfo* rp = result; rp != nullptr; rp = rp->ai_next) {
        SOCKET s = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (s == INVALID_SOCKET) {
            continue;
        }
        if (::connect(s, rp->ai_addr, static_cast<int>(rp->ai_addrlen)) == 0) {
            connected = fromWinSocket(s);
            break;
        }
        errorOut = getLastSocketErrorString();
        ::closesocket(s);
    }

    ::freeaddrinfo(result);
    if (connected == kInvalidSocket && errorOut.empty()) {
        errorOut = "Unable to connect to " + host + ":" + portStr;
    }
    return connected;
}

SocketHandle bindAndListen(const std::string& host, std::uint16_t port, int backlog, std::string& errorOut) {
    SOCKET s = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        errorOut = "socket() failed: " + getLastSocketErrorString();
        return kInvalidSocket;
    }

    BOOL opt = TRUE;
    ::setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    if (host.empty() || host == "0.0.0.0") {
        addr.sin_addr.s_addr = INADDR_ANY;
    } else if (::inet_pton(AF_INET, host.c_str(), &addr.sin_addr) <= 0) {
        errorOut = "Invalid bind IPv4 address: " + host;
        ::closesocket(s);
        return kInvalidSocket;
    }

    if (::bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        errorOut = "bind() failed: " + getLastSocketErrorString();
        ::closesocket(s);
        return kInvalidSocket;
    }

    if (::listen(s, backlog) == SOCKET_ERROR) {
        errorOut = "listen() failed: " + getLastSocketErrorString();
        ::closesocket(s);
        return kInvalidSocket;
    }

    return fromWinSocket(s);
}

std::uint16_t getBoundPort(SocketHandle listenSock) {
    if (listenSock == kInvalidSocket) {
        return 0;
    }
    sockaddr_in addr{};
    int len = sizeof(addr);
    if (::getsockname(toWinSocket(listenSock), reinterpret_cast<sockaddr*>(&addr), &len) == 0) {
        return ntohs(addr.sin_port);
    }
    return 0;
}

SocketHandle acceptClient(SocketHandle listenSock, std::string& peerIpOut) {
    sockaddr_in clientAddr{};
    int addrLen = sizeof(clientAddr);
    SOCKET clientSock = ::accept(toWinSocket(listenSock), reinterpret_cast<sockaddr*>(&clientAddr), &addrLen);
    if (clientSock == INVALID_SOCKET) {
        return kInvalidSocket;
    }
    char ipBuf[INET_ADDRSTRLEN] = {};
    if (::inet_ntop(AF_INET, &clientAddr.sin_addr, ipBuf, sizeof(ipBuf)) != nullptr) {
        peerIpOut = ipBuf;
    } else {
        peerIpOut = "unknown";
    }
    return fromWinSocket(clientSock);
}

bool sendAll(SocketHandle sock, const void* data, std::size_t length) {
    const auto* bytes = static_cast<const char*>(data);
    std::size_t totalSent = 0;
    while (totalSent < length) {
        const std::size_t remaining = length - totalSent;
        const int chunk = static_cast<int>(std::min<std::size_t>(
            remaining, static_cast<std::size_t>(std::numeric_limits<int>::max())));
        const int n = ::send(toWinSocket(sock), bytes + totalSent, chunk, 0);
        if (n <= 0) {
            return false;
        }
        totalSent += static_cast<std::size_t>(n);
    }
    return true;
}

bool recvAll(SocketHandle sock, void* buffer, std::size_t length) {
    auto* bytes = static_cast<char*>(buffer);
    std::size_t totalRead = 0;
    while (totalRead < length) {
        const std::size_t remaining = length - totalRead;
        const int chunk = static_cast<int>(std::min<std::size_t>(
            remaining, static_cast<std::size_t>(std::numeric_limits<int>::max())));
        const int n = ::recv(toWinSocket(sock), bytes + totalRead, chunk, 0);
        if (n <= 0) {
            return false;
        }
        totalRead += static_cast<std::size_t>(n);
    }
    return true;
}

void shutdownSocket(SocketHandle sock) {
    if (sock != kInvalidSocket) {
        ::shutdown(toWinSocket(sock), SD_BOTH);
    }
}

void closeSocket(SocketHandle sock) {
    if (sock != kInvalidSocket) {
        ::closesocket(toWinSocket(sock));
    }
}

std::string getLastSocketErrorString() {
    return "WSAError " + std::to_string(::WSAGetLastError());
}

} // namespace codearena::platform
