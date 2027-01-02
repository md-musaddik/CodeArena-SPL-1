#pragma once

#include "common/EnvConfig.hpp"
#include "database/ActivityLogRepository.hpp"
#include "database/DatabaseManager.hpp"
#include "database/SessionRepository.hpp"
#include "database/UserRepository.hpp"
#include "network/TCPServer.hpp"
#include "server/AuthMiddleware.hpp"
#include "server/RequestRouter.hpp"
#include "server/handlers/AuthHandler.hpp"
#include "server/handlers/UserHandler.hpp"
#include "server/services/AuthService.hpp"
#include "server/services/UserService.hpp"

#include <string>

namespace codearena::server {

class ApplicationServer {
public:
    explicit ApplicationServer(ServerConfig config);

    bool initialize(bool skipDatabase, std::string& errorOut);
    bool runSeedOnly(std::string& errorOut);
    void run();
    void stop();

private:
    void registerSystemRoutes();
    void registerAuthAndUserRoutes();

    ServerConfig config_;
    db::DatabaseManager dbManager_;
    db::UserRepository userRepo_;
    db::SessionRepository sessionRepo_;
    db::ActivityLogRepository activityRepo_;

    AuthMiddleware authMiddleware_;
    AuthService authService_;
    UserService userService_;
    AuthHandler authHandler_;
    UserHandler userHandler_;

    RequestRouter router_;
    network::TCPServer tcpServer_;
};

} // namespace codearena::server
