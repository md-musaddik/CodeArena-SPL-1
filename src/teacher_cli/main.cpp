#include "common/ConsoleUI.hpp"
#include "common/IdGenerator.hpp"
#include "common/ProtocolTypes.hpp"
#include "common/TimeUtils.hpp"
#include "network/TCPClient.hpp"
#include "platform/SocketUtils.hpp"
#include "platform/TerminalControl.hpp"

#include <cstdint>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    std::string host = "127.0.0.1";
    std::uint16_t port = 8080;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--host" && i + 1 < argc) {
            host = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            port = static_cast<std::uint16_t>(std::stoi(argv[++i]));
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: teacher_cli [--host 127.0.0.1] [--port 8080]\n";
            return 0;
        }
    }

    codearena::platform::setupConsole();
    codearena::platform::SocketInitializer sockInit;
    if (!sockInit.isInitialized()) {
        codearena::ui::ConsoleUI::printError("Failed to initialize network stack.");
        return 1;
    }

    codearena::ui::ConsoleUI::clearScreen();
    codearena::ui::ConsoleUI::printBanner(
        "CODEARENA — TEACHER / INSTRUCTOR CLI (v0.1.0)",
        "Target Server: " + host + ":" + std::to_string(port));

    codearena::network::TCPClient client(host, port);
    std::string err;
    if (!client.connectToServer(err)) {
        codearena::ui::ConsoleUI::printError("Cannot connect to server: " + err);
        return 1;
    }
    codearena::ui::ConsoleUI::printSuccess("Connected to CodeArena server.");

    bool running = true;
    while (running) {
        std::cout << "\n--- Teacher CLI (Module 0 Foundation) ---\n"
                  << "1. Ping Server (Health Check)\n"
                  << "2. Register as Instructor (Invite Code) [Module 1 — Next]\n"
                  << "3. Login as Instructor / Admin          [Module 1 — Next]\n"
                  << "0. Exit\n";

        const int choice = codearena::ui::ConsoleUI::promptMenuChoice("Select option: ", 0, 3);
        if (choice == 0) {
            running = false;
        } else if (choice == 1) {
            codearena::protocol::RequestPacket req;
            req.requestId = codearena::IdGenerator::nextRequestId();
            req.action = codearena::protocol::Action::kPing;

            auto resp = client.sendRequest(req, err);
            if (!resp.has_value()) {
                codearena::ui::ConsoleUI::printError("Ping failed: " + err);
                break;
            }
            if (resp->isOk()) {
                const auto serverUtc = resp->data.value("serverTimeUtc", std::int64_t{0});
                const bool dbOk = resp->data.value("dbConnected", false);
                codearena::ui::ConsoleUI::printSuccess(
                    "Server alive | DB Connected: " + std::string(dbOk ? "YES" : "NO") +
                    " | Server Time: " + codearena::TimeUtils::formatLocalDateTime(serverUtc));
            } else {
                codearena::ui::ConsoleUI::printError(resp->message);
            }
        } else {
            codearena::ui::ConsoleUI::printWarning("Module 1 (AuthMenu & UserMgmtMenu) will plug in here.");
        }
    }

    client.disconnect();
    codearena::ui::ConsoleUI::printInfo("Disconnected from CodeArena. Goodbye!");
    return 0;
}
