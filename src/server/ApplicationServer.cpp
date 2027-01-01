#include "server/ApplicationServer.hpp"

#include "common/Logger.hpp"
#include "common/ProtocolTypes.hpp"
#include "common/TimeUtils.hpp"

namespace codearena::server {

ApplicationServer::ApplicationServer(ServerConfig config)
    : config_(std::move(config)),
      tcpServer_(config_.serverHost, config_.serverPort) {}

bool ApplicationServer::initialize(bool skipDatabase, std::string& errorOut) {
    if (!skipDatabase) {
        if (!dbManager_.connect(config_.mongodbUri, config_.dbName, errorOut)) {
            return false;
        }
        if (!dbManager_.ensureIndexes(errorOut)) {
            return false;
        }
    } else {
        Logger::warn("Starting server in --no-db smoke-test mode (MongoDB skipped).");
    }

    registerSystemRoutes();

    tcpServer_.setRequestHandler(
        [this](const protocol::RequestPacket& req, const std::string& peerIp) {
            return router_.dispatch(req, peerIp);
        });

    tcpServer_.setDisconnectHandler(
        [](const std::string& /*lastToken*/, const std::string& peerIp) {
            Logger::info("Active session disconnected abruptly from " + peerIp);
            // Module 6 hook: persist UNEXPECTED_DISCONNECT event in activity_logs.
        });

    return tcpServer_.bindAndStart(errorOut);
}

void ApplicationServer::registerSystemRoutes() {
    router_.registerAction(
        protocol::Action::kPing,
        [this](const protocol::RequestPacket& req, const std::string& /*peerIp*/) {
            nlohmann::json data = {
                {"server", "CodeArena"},
                {"version", "0.1.0"},
                {"serverTimeUtc", TimeUtils::nowUtcEpoch()},
                {"dbConnected", dbManager_.isConnected()}
            };
            return protocol::ResponsePacket::ok(req.requestId, "pong", std::move(data));
        });

    // Module 1 (Musaddik): Register AuthHandler and UserHandler actions here.
    // Module 2 (Sabbir):   Register ProblemHandler and ContestHandler actions here.
}

void ApplicationServer::run() {
    tcpServer_.runAcceptLoop();
}

void ApplicationServer::stop() {
    tcpServer_.stop();
}

} // namespace codearena::server
