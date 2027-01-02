#include "server/ApplicationServer.hpp"

#include "common/Logger.hpp"
#include "common/ProtocolTypes.hpp"
#include "common/TimeUtils.hpp"
#include "server/SeedRunner.hpp"

#include <utility>

namespace codearena::server {

ApplicationServer::ApplicationServer(ServerConfig config)
    : config_(std::move(config)),
      userRepo_(dbManager_),
      sessionRepo_(dbManager_),
      activityRepo_(dbManager_),
      problemRepo_(dbManager_),
      contestRepo_(dbManager_),
      authMiddleware_(sessionRepo_, userRepo_),
      authService_(config_, userRepo_, sessionRepo_, activityRepo_),
      userService_(userRepo_, sessionRepo_, activityRepo_),
      problemService_(problemRepo_, contestRepo_, activityRepo_),
      contestService_(contestRepo_, problemRepo_, activityRepo_),
      authHandler_(authService_, authMiddleware_),
      userHandler_(userService_, authMiddleware_),
      problemHandler_(problemService_, authMiddleware_),
      contestHandler_(contestService_, authMiddleware_),
      tcpServer_(config_.serverHost, config_.serverPort) {}

bool ApplicationServer::runSeedOnly(std::string& errorOut) {
    if (!dbManager_.connect(config_.mongodbUri, config_.dbName, errorOut)) {
        return false;
    }
    if (!dbManager_.ensureIndexes(errorOut)) {
        return false;
    }
    return SeedRunner::seedInitialAdmin(config_, userRepo_, errorOut);
}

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
    if (!skipDatabase) {
        registerAuthAndUserRoutes();
        registerProblemAndContestRoutes();
    }

    tcpServer_.setRequestHandler(
        [this](const protocol::RequestPacket& req, const std::string& peerIp) {
            return router_.dispatch(req, peerIp);
        });

    tcpServer_.setDisconnectHandler(
        [this, skipDatabase](const std::string& lastToken, const std::string& peerIp) {
            Logger::info("Active session disconnected abruptly from " + peerIp);
            if (skipDatabase || !dbManager_.isConnected() || lastToken.empty()) {
                return;
            }
            if (auto sess = sessionRepo_.findByToken(lastToken); sess.has_value()) {
                std::string username;
                if (auto user = userRepo_.findByUserId(sess->userId); user.has_value()) {
                    username = user->username;
                }
                activityRepo_.logBestEffort(
                    sess->userId,
                    username,
                    "UNEXPECTED_DISCONNECT",
                    "Client TCP connection dropped without logout from " + peerIp);
            }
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
}

void ApplicationServer::registerAuthAndUserRoutes() {
    authHandler_.registerRoutes(router_);
    userHandler_.registerRoutes(router_);
    Logger::info("Registered Module 1 Authentication & User Management routes (12 actions).");
}

void ApplicationServer::registerProblemAndContestRoutes() {
    problemHandler_.registerRoutes(router_);
    contestHandler_.registerRoutes(router_);
    Logger::info("Registered Module 2 Problem & Contest Management routes (18 actions).");
}

void ApplicationServer::run() {
    tcpServer_.runAcceptLoop();
}

void ApplicationServer::stop() {
    tcpServer_.stop();
}

} // namespace codearena::server
