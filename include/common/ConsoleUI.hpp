#pragma once

#include <string>
#include <vector>

namespace codearena::ui {

class ConsoleUI {
public:
    static void clearScreen();
    static void printBanner(const std::string& title, const std::string& subtitle = "");
    static void printDivider(int width = 72);

    static void printSuccess(const std::string& message);
    static void printError(const std::string& message);
    static void printWarning(const std::string& message);
    static void printInfo(const std::string& message);

    static void printTable(
        const std::vector<std::string>& headers,
        const std::vector<std::vector<std::string>>& rows);

    static std::string promptLine(const std::string& prompt);
    static int promptMenuChoice(const std::string& prompt, int minVal, int maxVal);
    static void pauseForEnter();
};

} // namespace codearena::ui
