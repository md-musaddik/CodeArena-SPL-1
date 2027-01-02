#include "common/ConsoleUI.hpp"
#include "platform/SocketUtils.hpp"
#include "platform/TerminalControl.hpp"
#include "teacher_cli/TeacherApp.hpp"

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
            try {
                const std::string portArg = argv[++i];
                std::size_t idx = 0;
                const int parsed = std::stoi(portArg, &idx);
                if (idx != portArg.size() || parsed <= 0 || parsed > 65535) {
                    codearena::ui::ConsoleUI::printError("Port must be between 1 and 65535.");
                    return 1;
                }
                port = static_cast<std::uint16_t>(parsed);
            } catch (...) {
                codearena::ui::ConsoleUI::printError("Invalid --port value.");
                return 1;
            }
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

    codearena::teacher_cli::TeacherApp app(host, port);
    return app.run();
}
