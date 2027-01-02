#pragma once

#include "common/EnvConfig.hpp"
#include "database/ActivityLogRepository.hpp"
#include "database/ContestRepository.hpp"
#include "database/DatabaseManager.hpp"
#include "database/ProblemRepository.hpp"
#include "database/SessionRepository.hpp"
#include "database/UserRepository.hpp"
#include "network/TCPServer.hpp"
#include "server/AuthMiddleware.hpp"
#include "server/RequestRouter.hpp"
#include "server/handlers/AuthHandler.hpp"
#include "server/handlers/ContestHandler.hpp"
#include "server/handlers/ProblemHandler.hpp"
#include "server/handlers/UserHandler.hpp"
#include "server/services/AuthService.hpp"
#include "server/services/ContestService.hpp"
#include "server/services/ProblemService.hpp"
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
    void registerProblemAndContestRoutes();

    ServerConfig config_;
    db::DatabaseManager dbManager_;
    db::UserRepository userRepo_;
    db::SessionRepository sessionRepo_;
    db::ActivityLogRepository activityRepo_;
    db::ProblemRepository problemRepo_;
    db::ContestRepository contestRepo_;

    AuthMiddleware authMiddleware_;
    AuthService authService_;
    UserService userService_;
    ProblemService problemService_;
    ContestService contestService_;
    AuthHandler authHandler_;
    UserHandler userHandler_;
    ProblemHandler problemHandler_;
    ContestHandler contestHandler_;

    RequestRouter router_;
    network::TCPServer tcpServer_;
};

} // namespace codearena::server
