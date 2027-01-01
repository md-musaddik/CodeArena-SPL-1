#include "common/ConsoleUI.hpp"

#include <algorithm>
#include <iomanip>
#include <iostream>

namespace codearena::ui {

namespace {
constexpr const char* kReset = "\x1b[0m";
constexpr const char* kBold = "\x1b[1m";
constexpr const char* kCyan = "\x1b[36m";
constexpr const char* kGreen = "\x1b[32m";
constexpr const char* kRed = "\x1b[31m";
constexpr const char* kYellow = "\x1b[33m";
constexpr const char* kBlue = "\x1b[34m";
} // namespace

void ConsoleUI::clearScreen() {
    std::cout << "\x1b[2J\x1b[H" << std::flush;
}

void ConsoleUI::printBanner(const std::string& title, const std::string& subtitle) {
    printDivider(72);
    std::cout << kBold << kCyan << "  " << title << kReset << '\n';
    if (!subtitle.empty()) {
        std::cout << "  " << subtitle << '\n';
    }
    printDivider(72);
}

void ConsoleUI::printDivider(int width) {
    std::cout << kBlue << std::string(static_cast<std::size_t>(std::max(10, width)), '=') << kReset << '\n';
}

void ConsoleUI::printSuccess(const std::string& message) {
    std::cout << kGreen << "[OK] " << kReset << message << '\n';
}

void ConsoleUI::printError(const std::string& message) {
    std::cout << kRed << "[ERROR] " << kReset << message << '\n';
}

void ConsoleUI::printWarning(const std::string& message) {
    std::cout << kYellow << "[WARN] " << kReset << message << '\n';
}

void ConsoleUI::printInfo(const std::string& message) {
    std::cout << kCyan << "[INFO] " << kReset << message << '\n';
}

void ConsoleUI::printTable(
    const std::vector<std::string>& headers,
    const std::vector<std::vector<std::string>>& rows) {
    if (headers.empty()) {
        return;
    }

    std::vector<std::size_t> widths(headers.size(), 0);
    for (std::size_t i = 0; i < headers.size(); ++i) {
        widths[i] = headers[i].size();
    }
    for (const auto& row : rows) {
        for (std::size_t i = 0; i < std::min(row.size(), widths.size()); ++i) {
            widths[i] = std::max(widths[i], row[i].size());
        }
    }

    auto printSeparator = [&]() {
        std::cout << '+';
        for (std::size_t w : widths) {
            std::cout << std::string(w + 2, '-') << '+';
        }
        std::cout << '\n';
    };

    printSeparator();
    std::cout << '|';
    for (std::size_t i = 0; i < headers.size(); ++i) {
        std::cout << ' ' << kBold << std::left << std::setw(static_cast<int>(widths[i]))
                  << headers[i] << kReset << " |";
    }
    std::cout << '\n';
    printSeparator();

    for (const auto& row : rows) {
        std::cout << '|';
        for (std::size_t i = 0; i < headers.size(); ++i) {
            const std::string cell = (i < row.size()) ? row[i] : "";
            std::cout << ' ' << std::left << std::setw(static_cast<int>(widths[i])) << cell << " |";
        }
        std::cout << '\n';
    }
    printSeparator();
}

std::string ConsoleUI::promptLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

int ConsoleUI::promptMenuChoice(const std::string& prompt, int minVal, int maxVal) {
    while (true) {
        const std::string raw = promptLine(prompt);
        if (!std::cin.good()) {
            return minVal;
        }
        try {
            std::size_t idx = 0;
            const int choice = std::stoi(raw, &idx);
            if (idx == raw.size() && choice >= minVal && choice <= maxVal) {
                return choice;
            }
        } catch (...) {
            // Re-prompt below
        }
        printError("Invalid choice. Enter a number between " +
                   std::to_string(minVal) + " and " + std::to_string(maxVal) + ".");
    }
}

void ConsoleUI::pauseForEnter() {
    std::cout << "\nPress Enter to continue..." << std::flush;
    std::string dummy;
    std::getline(std::cin, dummy);
}

} // namespace codearena::ui
