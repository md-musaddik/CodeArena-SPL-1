#include "common/EnvConfig.hpp"
#include "common/Logger.hpp"
#include "platform/SocketUtils.hpp"
#include "server/ApplicationServer.hpp"

#include <csignal>
#include <cstdint>
#include <iostream>
#include <string>

namespace {
codearena::server::ApplicationServer* gServerInstance = nullptr;

void handleShutdownSignal(int /*sig*/) {
    if (gServerInstance != nullptr) {
        gServerInstance->stop();
    }
}
} // namespace

int main(int argc, char* argv[]) {
    std::string envFile = ".env";
    std::uint16_t portOverride = 0;
    bool skipDb = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--env" && i + 1 < argc) {
            envFile = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            portOverride = static_cast<std::uint16_t>(std::stoi(argv[++i]));
        } else if (arg == "--no-db") {
            skipDb = true;
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: codearena_server [--env .env] [--port 8080] [--no-db]\n";
            return 0;
        }
    }

    codearena::platform::SocketInitializer sockInit;
    if (!sockInit.isInitialized()) {
        codearena::Logger::error("Failed to initialize network stack.");
        return 1;
    }

    codearena::ServerConfig config = codearena::EnvConfig::load(envFile);
    if (portOverride != 0) {
        config.serverPort = portOverride;
    }

    codearena::server::ApplicationServer server(config);
    gServerInstance = &server;
    std::signal(SIGINT, handleShutdownSignal);
    std::signal(SIGTERM, handleShutdownSignal);

    std::string err;
    if (!server.initialize(skipDb, err)) {
        codearena::Logger::error("Server startup failed: " + err);
        gServerInstance = nullptr;
        return 1;
    }

    codearena::Logger::info("CodeArena Central Application Server is ready. Press Ctrl+C to stop.");
    server.run();

    gServerInstance = nullptr;
    codearena::Logger::info("CodeArena server shut down cleanly.");
    return 0;
}
