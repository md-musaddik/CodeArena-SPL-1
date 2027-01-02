#include "teacher_cli/ProblemMenu.hpp"

#include "common/ConsoleUI.hpp"
#include "common/ProtocolTypes.hpp"
#include "common/models/Problem.hpp"
#include "teacher_cli/TeacherApp.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <sstream>
#include <string>
#include <vector>

namespace codearena::teacher_cli {

namespace {

constexpr std::size_t kMaxTestFileBytes = 1024U * 1024U; // 1 MiB

std::string promptMultiline(const std::string& label, bool keepTrailingNewline = false) {
    std::cout << label << " (enter a single '.' on its own line to finish):\n";
    std::string result;
    while (true) {
        std::string line = ui::ConsoleUI::promptLine("");
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line == ".") {
            break;
        }
        result += line;
        result.push_back('\n');
    }
    if (!keepTrailingNewline && !result.empty() && result.back() == '\n') {
        result.pop_back();
    }
    return result;
}

std::vector<std::string> splitTags(const std::string& raw) {
    std::vector<std::string> tags;
    std::stringstream ss(raw);
    std::string token;
    while (std::getline(ss, token, ',')) {
        const std::string cleaned = TeacherApp::trim(token);
        if (!cleaned.empty()) {
            tags.push_back(cleaned);
        }
    }
    return tags;
}

std::string joinTags(const std::vector<std::string>& tags) {
    std::string out;
    for (std::size_t i = 0; i < tags.size(); ++i) {
        if (i > 0) {
            out += ", ";
        }
        out += tags[i];
    }
    return out;
}

bool parsePositiveIntOrDefault(const std::string& raw, int defaultVal, int& outVal) {
    const std::string trimmed = TeacherApp::trim(raw);
    if (trimmed.empty()) {
        outVal = defaultVal;
        return true;
    }
    try {
        std::size_t idx = 0;
        const int val = std::stoi(trimmed, &idx);
        if (idx == trimmed.size() && val > 0) {
            outVal = val;
            return true;
        }
    } catch (...) {
        // Fall through
    }
    return false;
}

bool confirmAction(const std::string& prompt) {
    const std::string ans = TeacherApp::toUpperAscii(
        TeacherApp::trim(ui::ConsoleUI::promptLine(prompt + " [y/N]: ")));
    return ans == "Y" || ans == "YES";
}

std::string previewText(const std::string& text, std::size_t maxLen = 28) {
    std::string out;
    out.reserve(std::min(text.size(), maxLen + 3));
    for (char ch : text) {
        if (ch == '\r') {
            continue;
        }
        out.push_back((ch == '\n' || ch == '\t') ? ' ' : ch);
        if (out.size() >= maxLen) {
            if (text.size() > maxLen) {
                out += "...";
            }
            break;
        }
    }
    return out.empty() ? "(empty)" : out;
}

std::string stripQuotes(const std::string& raw) {
    std::string s = TeacherApp::trim(raw);
    if (s.size() >= 2 &&
        ((s.front() == '"' && s.back() == '"') || (s.front() == '\'' && s.back() == '\''))) {
        return s.substr(1, s.size() - 2);
    }
    return s;
}

bool readFileContents(const std::string& rawPath, std::string& contentOut, std::string& errorOut) {
    const std::string path = stripQuotes(rawPath);
    if (path.empty()) {
        errorOut = "File path is required.";
        return false;
    }

    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        errorOut = "Cannot open file: " + path;
        return false;
    }

    const std::streampos endPos = file.tellg();
    if (endPos < 0) {
        errorOut = "Failed to determine size of file: " + path;
        return false;
    }
    const auto fileSize = static_cast<std::size_t>(endPos);
    if (fileSize > kMaxTestFileBytes) {
        errorOut = "File exceeds 1 MiB limit: " + path;
        return false;
    }

    file.seekg(0, std::ios::beg);
    contentOut.assign(
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>());
    return true;
}

bool promptIsHidden() {
    std::cout << "Visibility:\n"
              << "1. Public Sample Test Case\n"
              << "2. Hidden Judge Test Case\n";
    const int choice = ui::ConsoleUI::promptMenuChoice("Select visibility: ", 1, 2);
    return choice == 2;
}

} // namespace

ProblemMenu::ProblemMenu(TeacherApp& app) : app_(app) {}

void ProblemMenu::showProblemMenu() {
    while (app_.hasSession()) {
        std::cout << "\n--- Problem Management ---\n"
                  << "1. List / Filter Problems\n"
                  << "2. View Problem Details\n"
                  << "3. Create Problem\n"
                  << "4. Update Problem\n"
                  << "5. Delete Problem\n"
                  << "6. Manage Test Cases (Add / List / Delete)\n"
                  << "0. Back\n";

        const int choice = ui::ConsoleUI::promptMenuChoice("Select option: ", 0, 6);
        switch (choice) {
            case 1:
                handleListProblems();
                break;
            case 2:
                handleViewProblem();
                break;
            case 3:
                handleCreateProblem();
                break;
            case 4:
                handleUpdateProblem();
                break;
            case 5:
                handleDeleteProblem();
                break;
            case 6:
                showTestCaseMenu();
                break;
            case 0:
                return;
            default:
                break;
        }
    }
}

void ProblemMenu::handleListProblems() {
    std::string difficulty = TeacherApp::toUpperAscii(
        TeacherApp::trim(ui::ConsoleUI::promptLine("Difficulty filter [ALL/EASY/MEDIUM/HARD] (Enter=ALL): ")));
    if (difficulty.empty()) {
        difficulty = "ALL";
    }
    if (difficulty != "ALL" && difficulty != "EASY" && difficulty != "MEDIUM" && difficulty != "HARD") {
        ui::ConsoleUI::printError("Invalid difficulty filter. Use ALL, EASY, MEDIUM, or HARD.");
        return;
    }

    const std::string tag = TeacherApp::trim(ui::ConsoleUI::promptLine("Tag filter (optional): "));
    const nlohmann::json payload{
        {"difficulty", difficulty},
        {"tag", tag}
    };

    auto resp = app_.sendAuthorizedRequest(protocol::Action::kProblemList, payload);
    if (!resp.has_value()) {
        return;
    }
    if (!resp->isOk()) {
        ui::ConsoleUI::printError("Failed to list problems (" + std::to_string(resp->code) +
                                  "): " + resp->message);
        return;
    }
    if (!resp->data.contains("problems") || !resp->data["problems"].is_array() ||
        resp->data["problems"].empty()) {
        ui::ConsoleUI::printInfo("No problems matched the filter criteria.");
        return;
    }

    std::vector<std::vector<std::string>> rows;
    for (const auto& item : resp->data["problems"]) {
        if (!item.is_object()) {
            continue;
        }
        const models::Problem p = models::Problem::fromJson(item);
        const std::string tagsText = p.tags.empty() ? "-" : joinTags(p.tags);
        const std::string limitsText =
            std::to_string(p.timeLimitMs) + " / " + std::to_string(p.memoryLimitKb);
        const std::string countsText =
            std::to_string(p.publicTestCount) + " pub / " +
            std::to_string(p.hiddenTestCount) + " hid";

        rows.push_back({
            p.problemId,
            p.title,
            models::difficultyToString(p.difficulty),
            tagsText,
            limitsText,
            countsText,
            p.createdBy
        });
    }

    if (rows.empty()) {
        ui::ConsoleUI::printInfo("No problems matched the filter criteria.");
        return;
    }

    ui::ConsoleUI::printTable(
        {"Problem ID", "Title", "Difficulty", "Tags", "Limits (ms/KB)", "Tests", "Created By"},
        rows);
}

void ProblemMenu::handleViewProblem() {
    const std::string problemId = TeacherApp::trim(ui::ConsoleUI::promptLine("Problem ID: "));
    if (problemId.empty()) {
        ui::ConsoleUI::printError("Problem ID is required.");
        return;
    }

    auto resp = app_.sendAuthorizedRequest(
        protocol::Action::kProblemGet,
        nlohmann::json{{"problemId", problemId}});
    if (!resp.has_value()) {
        return;
    }
    if (!resp->isOk()) {
        ui::ConsoleUI::printError("Failed to fetch problem (" + std::to_string(resp->code) +
                                  "): " + resp->message);
        return;
    }
    if (!resp->data.contains("problem") || !resp->data["problem"].is_object()) {
        ui::ConsoleUI::printError("Server returned an incomplete problem response.");
        return;
    }

    const models::Problem p = models::Problem::fromJson(resp->data["problem"]);
    std::cout << "\n--- Problem " << p.problemId << " ---\n"
              << "  Title        : " << p.title << '\n'
              << "  Difficulty   : " << models::difficultyToString(p.difficulty) << '\n'
              << "  Tags         : " << (p.tags.empty() ? "-" : joinTags(p.tags)) << '\n'
              << "  Time Limit   : " << p.timeLimitMs << " ms\n"
              << "  Memory Limit : " << p.memoryLimitKb << " KB\n"
              << "  Created By   : " << p.createdBy << '\n'
              << "  Tests        : " << p.publicTestCount << " public / "
              << p.hiddenTestCount << " hidden\n"
              << "\nStatement:\n" << p.statement << '\n';
    if (!p.inputFormat.empty()) {
        std::cout << "\nInput Format:\n" << p.inputFormat << '\n';
    }
    if (!p.outputFormat.empty()) {
        std::cout << "\nOutput Format:\n" << p.outputFormat << '\n';
    }
    if (!p.constraints.empty()) {
        std::cout << "\nConstraints:\n" << p.constraints << '\n';
    }
    if (!p.testCases.empty()) {
        std::cout << "\nTest Cases:\n";
        std::vector<std::vector<std::string>> rows;
        for (const auto& tc : p.testCases) {
            rows.push_back({
                std::to_string(tc.order),
                tc.testCaseId,
                tc.isHidden ? "HIDDEN" : "PUBLIC",
                previewText(tc.inputData),
                previewText(tc.expectedOutput)
            });
        }
        ui::ConsoleUI::printTable(
            {"Order", "Test Case ID", "Visibility", "Input Preview", "Output Preview"},
            rows);
    }
}

void ProblemMenu::handleCreateProblem() {
    std::cout << "\n--- Create Problem ---\n";
    const std::string title = TeacherApp::trim(ui::ConsoleUI::promptLine("Title: "));
    if (title.empty()) {
        ui::ConsoleUI::printError("Title is required.");
        return;
    }

    const std::string statement = promptMultiline("Statement");
    if (statement.empty()) {
        ui::ConsoleUI::printError("Statement is required.");
        return;
    }

    const std::string inputFormat = TeacherApp::trim(ui::ConsoleUI::promptLine("Input Format (optional): "));
    const std::string outputFormat = TeacherApp::trim(ui::ConsoleUI::promptLine("Output Format (optional): "));
    const std::string constraints = TeacherApp::trim(ui::ConsoleUI::promptLine("Constraints (optional): "));

    std::string difficulty = TeacherApp::toUpperAscii(
        TeacherApp::trim(ui::ConsoleUI::promptLine("Difficulty [EASY/MEDIUM/HARD] (Enter=EASY): ")));
    if (difficulty.empty()) {
        difficulty = "EASY";
    }
    if (!models::difficultyFromString(difficulty).has_value()) {
        ui::ConsoleUI::printError("Invalid difficulty. Use EASY, MEDIUM, or HARD.");
        return;
    }

    const std::vector<std::string> tags = splitTags(
        ui::ConsoleUI::promptLine("Tags (comma-separated, optional): "));

    int timeLimitMs = 1000;
    if (!parsePositiveIntOrDefault(
            ui::ConsoleUI::promptLine("Time Limit ms (Enter=1000): "), 1000, timeLimitMs)) {
        ui::ConsoleUI::printError("Invalid time limit.");
        return;
    }

    int memoryLimitKb = 262144;
    if (!parsePositiveIntOrDefault(
            ui::ConsoleUI::promptLine("Memory Limit KB (Enter=262144): "), 262144, memoryLimitKb)) {
        ui::ConsoleUI::printError("Invalid memory limit.");
        return;
    }

    const nlohmann::json payload{
        {"title", title},
        {"statement", statement},
        {"inputFormat", inputFormat},
        {"outputFormat", outputFormat},
        {"constraints", constraints},
        {"difficulty", difficulty},
        {"tags", tags},
        {"timeLimitMs", timeLimitMs},
        {"memoryLimitKb", memoryLimitKb}
    };

    auto resp = app_.sendAuthorizedRequest(protocol::Action::kProblemCreate, payload);
    if (!resp.has_value()) {
        return;
    }
    if (resp->isOk()) {
        std::string msg = "Problem created.";
        if (resp->data.contains("problem") && resp->data["problem"].is_object()) {
            const auto created = models::Problem::fromJson(resp->data["problem"]);
            msg += " ID: " + created.problemId + " | Title: " + created.title;
        }
        ui::ConsoleUI::printSuccess(msg);
    } else {
        ui::ConsoleUI::printError("Failed to create problem (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

void ProblemMenu::handleUpdateProblem() {
    const std::string problemId = TeacherApp::trim(ui::ConsoleUI::promptLine("Problem ID to update: "));
    if (problemId.empty()) {
        ui::ConsoleUI::printError("Problem ID is required.");
        return;
    }

    auto fetchResp = app_.sendAuthorizedRequest(
        protocol::Action::kProblemGet,
        nlohmann::json{{"problemId", problemId}});
    if (!fetchResp.has_value()) {
        return;
    }
    if (!fetchResp->isOk() || !fetchResp->data.contains("problem") ||
        !fetchResp->data["problem"].is_object()) {
        ui::ConsoleUI::printError("Failed to load problem (" + std::to_string(fetchResp->code) +
                                  "): " + fetchResp->message);
        return;
    }

    const models::Problem current = models::Problem::fromJson(fetchResp->data["problem"]);

    std::string title = TeacherApp::trim(
        ui::ConsoleUI::promptLine("Title (Enter to keep \"" + current.title + "\"): "));
    if (title.empty()) {
        title = current.title;
    }

    std::string statement = current.statement;
    if (confirmAction("Replace problem statement?")) {
        statement = promptMultiline("New Statement");
        if (statement.empty()) {
            ui::ConsoleUI::printError("Statement cannot be empty.");
            return;
        }
    }

    std::string inputFormat = TeacherApp::trim(
        ui::ConsoleUI::promptLine("Input Format (Enter to keep current): "));
    if (inputFormat.empty()) {
        inputFormat = current.inputFormat;
    }

    std::string outputFormat = TeacherApp::trim(
        ui::ConsoleUI::promptLine("Output Format (Enter to keep current): "));
    if (outputFormat.empty()) {
        outputFormat = current.outputFormat;
    }

    std::string constraints = TeacherApp::trim(
        ui::ConsoleUI::promptLine("Constraints (Enter to keep current): "));
    if (constraints.empty()) {
        constraints = current.constraints;
    }

    std::string difficulty = TeacherApp::toUpperAscii(TeacherApp::trim(
        ui::ConsoleUI::promptLine("Difficulty [EASY/MEDIUM/HARD] (Enter to keep " +
                                  models::difficultyToString(current.difficulty) + "): ")));
    if (difficulty.empty()) {
        difficulty = models::difficultyToString(current.difficulty);
    }
    if (!models::difficultyFromString(difficulty).has_value()) {
        ui::ConsoleUI::printError("Invalid difficulty.");
        return;
    }

    const std::string rawTags = ui::ConsoleUI::promptLine(
        "Tags comma-separated (Enter to keep \"" + joinTags(current.tags) + "\"): ");
    const std::vector<std::string> tags =
        TeacherApp::trim(rawTags).empty() ? current.tags : splitTags(rawTags);

    int timeLimitMs = current.timeLimitMs;
    if (!parsePositiveIntOrDefault(
            ui::ConsoleUI::promptLine("Time Limit ms (Enter to keep " +
                                      std::to_string(current.timeLimitMs) + "): "),
            current.timeLimitMs, timeLimitMs)) {
        ui::ConsoleUI::printError("Invalid time limit.");
        return;
    }

    int memoryLimitKb = current.memoryLimitKb;
    if (!parsePositiveIntOrDefault(
            ui::ConsoleUI::promptLine("Memory Limit KB (Enter to keep " +
                                      std::to_string(current.memoryLimitKb) + "): "),
            current.memoryLimitKb, memoryLimitKb)) {
        ui::ConsoleUI::printError("Invalid memory limit.");
        return;
    }

    const nlohmann::json payload{
        {"problemId", problemId},
        {"title", title},
        {"statement", statement},
        {"inputFormat", inputFormat},
        {"outputFormat", outputFormat},
        {"constraints", constraints},
        {"difficulty", difficulty},
        {"tags", tags},
        {"timeLimitMs", timeLimitMs},
        {"memoryLimitKb", memoryLimitKb}
    };

    auto resp = app_.sendAuthorizedRequest(protocol::Action::kProblemUpdate, payload);
    if (!resp.has_value()) {
        return;
    }
    if (resp->isOk()) {
        ui::ConsoleUI::printSuccess("Problem " + problemId + " updated successfully.");
    } else {
        ui::ConsoleUI::printError("Failed to update problem (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

void ProblemMenu::handleDeleteProblem() {
    const std::string problemId = TeacherApp::trim(ui::ConsoleUI::promptLine("Problem ID to delete: "));
    if (problemId.empty()) {
        ui::ConsoleUI::printError("Problem ID is required.");
        return;
    }
    if (!confirmAction("Delete problem " + problemId + "?")) {
        ui::ConsoleUI::printInfo("Deletion cancelled.");
        return;
    }

    auto resp = app_.sendAuthorizedRequest(
        protocol::Action::kProblemDelete,
        nlohmann::json{{"problemId", problemId}});
    if (!resp.has_value()) {
        return;
    }
    if (resp->isOk()) {
        ui::ConsoleUI::printSuccess("Problem " + problemId + " deleted.");
    } else if (resp->code == static_cast<int>(protocol::StatusCode::Conflict)) {
        ui::ConsoleUI::printError("Conflict (409): " + resp->message);
    } else {
        ui::ConsoleUI::printError("Failed to delete problem (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

void ProblemMenu::showTestCaseMenu() {
    const std::string problemId = TeacherApp::trim(ui::ConsoleUI::promptLine("Problem ID for test cases: "));
    if (problemId.empty()) {
        ui::ConsoleUI::printError("Problem ID is required.");
        return;
    }

    while (app_.hasSession()) {
        std::cout << "\n--- Test Cases for " << problemId << " ---\n"
                  << "1. List Test Cases\n"
                  << "2. Add Test Case (Interactive)\n"
                  << "3. Add Test Case (Load from .in / .out files)\n"
                  << "4. Delete Test Case\n"
                  << "0. Back\n";

        const int choice = ui::ConsoleUI::promptMenuChoice("Select option: ", 0, 4);
        switch (choice) {
            case 1:
                handleListTestCases(problemId);
                break;
            case 2:
                handleAddTestCaseInteractive(problemId);
                break;
            case 3:
                handleAddTestCaseFromFiles(problemId);
                break;
            case 4:
                handleDeleteTestCase(problemId);
                break;
            case 0:
                return;
            default:
                break;
        }
    }
}

void ProblemMenu::handleListTestCases(const std::string& problemId) {
    auto resp = app_.sendAuthorizedRequest(
        protocol::Action::kTestCaseList,
        nlohmann::json{{"problemId", problemId}});
    if (!resp.has_value()) {
        return;
    }
    if (!resp->isOk()) {
        ui::ConsoleUI::printError("Failed to list test cases (" + std::to_string(resp->code) +
                                  "): " + resp->message);
        return;
    }
    if (!resp->data.contains("testCases") || !resp->data["testCases"].is_array() ||
        resp->data["testCases"].empty()) {
        ui::ConsoleUI::printInfo("No test cases found for problem " + problemId + ".");
        return;
    }

    std::vector<std::vector<std::string>> rows;
    for (const auto& item : resp->data["testCases"]) {
        if (!item.is_object()) {
            continue;
        }
        const models::TestCase tc = models::TestCase::fromJson(item);
        rows.push_back({
            std::to_string(tc.order),
            tc.testCaseId,
            tc.isHidden ? "HIDDEN" : "PUBLIC",
            previewText(tc.inputData),
            previewText(tc.expectedOutput)
        });
    }

    ui::ConsoleUI::printTable(
        {"Order", "Test Case ID", "Visibility", "Input Preview", "Output Preview"},
        rows);
}

void ProblemMenu::handleAddTestCaseInteractive(const std::string& problemId) {
    const std::string inputData = promptMultiline("Input Data (may be empty)", true);
    const std::string expectedOutput = promptMultiline("Expected Output", true);
    if (expectedOutput.empty()) {
        ui::ConsoleUI::printError("Expected output cannot be empty.");
        return;
    }
    const bool isHidden = promptIsHidden();

    const nlohmann::json payload{
        {"problemId", problemId},
        {"inputData", inputData},
        {"expectedOutput", expectedOutput},
        {"isHidden", isHidden}
    };

    auto resp = app_.sendAuthorizedRequest(protocol::Action::kTestCaseAdd, payload);
    if (!resp.has_value()) {
        return;
    }
    if (resp->isOk()) {
        std::string msg = "Test case added.";
        if (resp->data.contains("testCase") && resp->data["testCase"].is_object()) {
            const auto tc = models::TestCase::fromJson(resp->data["testCase"]);
            msg += " ID: " + tc.testCaseId + " | Order: " + std::to_string(tc.order) +
                   " | " + (tc.isHidden ? "HIDDEN" : "PUBLIC");
        }
        ui::ConsoleUI::printSuccess(msg);
    } else {
        ui::ConsoleUI::printError("Failed to add test case (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

void ProblemMenu::handleAddTestCaseFromFiles(const std::string& problemId) {
    const std::string inPath = ui::ConsoleUI::promptLine("Path to input (.in) file: ");
    const std::string outPath = ui::ConsoleUI::promptLine("Path to expected output (.out) file: ");

    std::string inputData;
    std::string expectedOutput;
    std::string fileErr;
    if (!readFileContents(inPath, inputData, fileErr)) {
        ui::ConsoleUI::printError(fileErr);
        return;
    }
    if (!readFileContents(outPath, expectedOutput, fileErr)) {
        ui::ConsoleUI::printError(fileErr);
        return;
    }
    if (expectedOutput.empty()) {
        ui::ConsoleUI::printError("Output file is empty.");
        return;
    }

    const bool isHidden = promptIsHidden();
    const nlohmann::json payload{
        {"problemId", problemId},
        {"inputData", inputData},
        {"expectedOutput", expectedOutput},
        {"isHidden", isHidden}
    };

    auto resp = app_.sendAuthorizedRequest(protocol::Action::kTestCaseAdd, payload);
    if (!resp.has_value()) {
        return;
    }
    if (resp->isOk()) {
        std::string msg = "Test case added from files.";
        if (resp->data.contains("testCase") && resp->data["testCase"].is_object()) {
            const auto tc = models::TestCase::fromJson(resp->data["testCase"]);
            msg += " ID: " + tc.testCaseId + " | Order: " + std::to_string(tc.order) +
                   " | " + (tc.isHidden ? "HIDDEN" : "PUBLIC");
        }
        ui::ConsoleUI::printSuccess(msg);
    } else {
        ui::ConsoleUI::printError("Failed to add test case (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

void ProblemMenu::handleDeleteTestCase(const std::string& problemId) {
    const std::string testCaseId = TeacherApp::trim(ui::ConsoleUI::promptLine("Test Case ID to delete: "));
    if (testCaseId.empty()) {
        ui::ConsoleUI::printError("Test Case ID is required.");
        return;
    }
    if (!confirmAction("Delete test case " + testCaseId + "?")) {
        ui::ConsoleUI::printInfo("Deletion cancelled.");
        return;
    }

    auto resp = app_.sendAuthorizedRequest(
        protocol::Action::kTestCaseDelete,
        nlohmann::json{{"problemId", problemId}, {"testCaseId", testCaseId}});
    if (!resp.has_value()) {
        return;
    }
    if (resp->isOk()) {
        ui::ConsoleUI::printSuccess("Test case " + testCaseId + " deleted.");
    } else {
        ui::ConsoleUI::printError("Failed to delete test case (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

} // namespace codearena::teacher_cli
