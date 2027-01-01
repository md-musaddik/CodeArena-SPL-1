#include "network/TCPServer.hpp"

#include "common/Logger.hpp"
#include "common/ProtocolCodec.hpp"
#include "platform/SocketUtils.hpp"

namespace codearena::network {

TCPServer::TCPServer(std::string bindHost, std::uint16_t listenPort)
    : bindHost_(std::move(bindHost)), listenPort_(listenPort) {}

TCPServer::~TCPServer() {
    stop();
}

void TCPServer::setRequestHandler(RequestCallback handler) {
    requestHandler_ = std::move(handler);
}

void TCPServer::setDisconnectHandler(DisconnectCallback handler) {
    disconnectHandler_ = std::move(handler);
}

bool TCPServer::bindAndStart(std::string& errorOut) {
    listenSocket_ = platform::bindAndListen(bindHost_, listenPort_, 64, errorOut);
    if (listenSocket_ == platform::kInvalidSocket) {
        return false;
    }
    boundPort_ = platform::getBoundPort(listenSocket_);
    running_.store(true);
    Logger::info("TCPServer listening on " + bindHost_ + ":" + std::to_string(boundPort_));
    return true;
}

void TCPServer::runAcceptLoop() {
    while (running_.load()) {
        std::string peerIp;
        platform::SocketHandle clientSock = platform::acceptClient(listenSocket_, peerIp);
        if (clientSock == platform::kInvalidSocket) {
            if (!running_.load()) {
                break;
            }
            continue;
        }

        Logger::info("Accepted client connection from " + peerIp);
        std::lock_guard<std::mutex> lock(threadsMutex_);
        workerThreads_.emplace_back(&TCPServer::handleClientConnection, this, clientSock, std::move(peerIp));
    }
}

void TCPServer::stop() {
    const bool wasRunning = running_.exchange(false);
    if (listenSocket_ != platform::kInvalidSocket) {
        platform::shutdownSocket(listenSocket_);
        platform::closeSocket(listenSocket_);
        listenSocket_ = platform::kInvalidSocket;
    }
    if (wasRunning) {
        Logger::info("TCPServer stopping; waiting for active client threads...");
    }

    std::vector<std::thread> toJoin;
    {
        std::lock_guard<std::mutex> lock(threadsMutex_);
        toJoin.swap(workerThreads_);
    }
    for (auto& t : toJoin) {
        if (t.joinable()) {
            t.join();
        }
    }
}

void TCPServer::handleClientConnection(platform::SocketHandle clientSock, std::string peerIp) {
    std::string lastToken;
    bool cleanLogout = false;

    while (running_.load()) {
        std::string err;
        auto rawReq = protocol::ProtocolCodec::recvJson(clientSock, err);
        if (!rawReq.has_value()) {
            break;
        }

        const protocol::RequestPacket req = protocol::RequestPacket::fromJson(*rawReq);
        if (!req.token.empty()) {
            lastToken = req.token;
        }
        if (req.action == protocol::Action::kAuthLogout) {
            cleanLogout = true;
        }

        protocol::ResponsePacket resp;
        if (requestHandler_) {
            resp = requestHandler_(req, peerIp);
        } else {
            resp = protocol::ResponsePacket::failure(
                req.requestId,
                protocol::StatusCode::ServiceUnavailable,
                "Server request router not configured");
        }

        std::string sendErr;
        if (!protocol::ProtocolCodec::sendJson(clientSock, resp.toJson(), sendErr)) {
            Logger::warn("Failed sending response to " + peerIp + ": " + sendErr);
            break;
        }
    }

    platform::shutdownSocket(clientSock);
    platform::closeSocket(clientSock);

    if (!cleanLogout && !lastToken.empty() && disconnectHandler_) {
        disconnectHandler_(lastToken, peerIp);
    }
    Logger::info("Client disconnected: " + peerIp);
}

} // namespace codearena::network
