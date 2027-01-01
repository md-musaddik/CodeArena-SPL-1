#pragma once

#include "common/EnvConfig.hpp"
#include "database/DatabaseManager.hpp"
#include "network/TCPServer.hpp"
#include "server/RequestRouter.hpp"

#include <string>

namespace codearena::server {

class ApplicationServer {
public:
    explicit ApplicationServer(ServerConfig config);

    bool initialize(bool skipDatabase, std::string& errorOut);
    void run();
    void stop();

private:
    void registerSystemRoutes();

    ServerConfig config_;
    db::DatabaseManager dbManager_;
    RequestRouter router_;
    network::TCPServer tcpServer_;
};

} // namespace codearena::server
