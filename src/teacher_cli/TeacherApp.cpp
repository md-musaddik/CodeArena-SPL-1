#include "teacher_cli/TeacherApp.hpp"

#include "common/ConsoleUI.hpp"
#include "common/IdGenerator.hpp"
#include "common/ProtocolTypes.hpp"
#include "common/TimeUtils.hpp"
#include "teacher_cli/AuthMenu.hpp"
#include "teacher_cli/ContestMenu.hpp"
#include "teacher_cli/ProblemMenu.hpp"
#include "teacher_cli/UserMgmtMenu.hpp"

#include <cctype>
#include <iostream>
#include <utility>

namespace codearena::teacher_cli {

namespace {

std::string toLowerAscii(const std::string& input) {
    std::string out = input;
    for (char& ch : out) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return out;
}

bool isSuspendedForbiddenResponse(const protocol::ResponsePacket& resp) {
    if (resp.code != static_cast<int>(protocol::StatusCode::Forbidden)) {
        return false;
    }
    const std::string lower = toLowerAscii(resp.message);
    return lower.find("account suspended") != std::string::npos ||
           lower.find("account is suspended") != std::string::npos ||
           lower.find("suspended account") != std::string::npos ||
           lower.find("has been suspended") != std::string::npos ||
           lower.find("user is suspended") != std::string::npos ||
           lower.find("user suspended") != std::string::npos;
}

} // namespace

TeacherApp::TeacherApp(std::string host, std::uint16_t port)
    : client_(std::move(host), port) {}

std::string TeacherApp::trim(const std::string& input) {
    std::size_t start = 0;
    while (start < input.size() &&
           std::isspace(static_cast<unsigned char>(input[start])) != 0) {
        ++start;
    }
    std::size_t end = input.size();
    while (end > start &&
           std::isspace(static_cast<unsigned char>(input[end - 1])) != 0) {
        --end;
    }
    return input.substr(start, end - start);
}

std::string TeacherApp::toUpperAscii(const std::string& input) {
    std::string out = input;
    for (char& ch : out) {
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    return out;
}

void TeacherApp::setSession(std::string token, models::User user) {
    sessionToken_ = std::move(token);
    currentUser_ = std::move(user);
}

void TeacherApp::setCurrentUser(models::User user) {
    currentUser_ = std::move(user);
}

void TeacherApp::clearSession() {
    sessionToken_.clear();
    currentUser_.reset();
}

std::optional<protocol::ResponsePacket> TeacherApp::sendRequest(
    const std::string& action,
    const nlohmann::json& payload,
    bool attachToken) {
    if (!client_.isConnected()) {
        ui::ConsoleUI::printError("Not connected to CodeArena server.");
        running_ = false;
        return std::nullopt;
    }

    protocol::RequestPacket req;
    req.requestId = IdGenerator::nextRequestId();
    req.action = action;
    req.token = attachToken ? sessionToken_ : "";
    req.payload = payload.is_object() ? payload : nlohmann::json::object();

    std::string err;
    auto resp = client_.sendRequest(req, err);
    if (!resp.has_value()) {
        ui::ConsoleUI::printError("Connection error: " + err);
        running_ = false;
        return std::nullopt;
    }

    return resp;
}

std::optional<protocol::ResponsePacket> TeacherApp::sendAuthorizedRequest(
    const std::string& action,
    const nlohmann::json& payload) {
    if (!hasSession()) {
        ui::ConsoleUI::printWarning("Please log in first.");
        return std::nullopt;
    }

    auto resp = sendRequest(action, payload, true);
    if (!resp.has_value()) {
        return std::nullopt;
    }

    if (resp->code == static_cast<int>(protocol::StatusCode::Unauthorized) ||
        isSuspendedForbiddenResponse(*resp)) {
        clearSession();
        ui::ConsoleUI::printError(resp->message.empty()
                                      ? "Session expired or account suspended. Please log in again."
                                      : resp->message + " Please log in again.");
        return std::nullopt;
    }

    return resp;
}

void TeacherApp::handlePing() {
    auto resp = sendRequest(protocol::Action::kPing, nlohmann::json::object(), false);
    if (!resp.has_value()) {
        return;
    }

    if (resp->isOk()) {
        const auto serverUtc = resp->data.value("serverTimeUtc", std::int64_t{0});
        const bool dbOk = resp->data.value("dbConnected", false);
        ui::ConsoleUI::printSuccess(
            "Server alive | DB Connected: " + std::string(dbOk ? "YES" : "NO") +
            " | Server Time: " + TimeUtils::formatLocalDateTime(serverUtc));
    } else {
        ui::ConsoleUI::printError(resp->message);
    }
}

void TeacherApp::showPreLoginMenu() {
    AuthMenu authMenu(*this);

    std::cout << "\n--- Teacher CLI Menu ---\n"
              << "1. Login as Instructor / Admin\n"
              << "2. Register as Instructor (Invite Code)\n"
              << "3. Ping Server (Health Check)\n"
              << "0. Exit\n";

    const int choice = ui::ConsoleUI::promptMenuChoice("Select option: ", 0, 3);
    switch (choice) {
        case 1:
            authMenu.handleLogin();
            break;
        case 2:
            authMenu.handleRegisterTeacher();
            break;
        case 3:
            handlePing();
            break;
        case 0:
            running_ = false;
            break;
        default:
            break;
    }
}

void TeacherApp::showAuthenticatedDashboard() {
    AuthMenu authMenu(*this);
    UserMgmtMenu userMgmtMenu(*this);
    ProblemMenu problemMenu(*this);
    ContestMenu contestMenu(*this);

    const auto& user = *currentUser_;
    const std::string deptDisplay = user.department.empty() ? "N/A" : user.department;
    const std::string subtitle = "User: " + user.username +
                                 " | Role: " + models::userRoleToString(user.role) +
                                 " | Dept: " + deptDisplay;

    std::cout << '\n';
    ui::ConsoleUI::printBanner("CODEARENA — TEACHER DASHBOARD", subtitle);
    std::cout << "1. User Management (List / Create / Suspend / Reset Password)\n"
              << "2. My Profile & Change Password\n"
              << "3. Problem Management (Problems & Test Cases)\n"
              << "4. Contest Management (Contests, Problems & Roster)\n"
              << "5. Ping Server (Health Check)\n"
              << "6. Logout\n"
              << "0. Exit\n";

    const int choice = ui::ConsoleUI::promptMenuChoice("Select option: ", 0, 6);
    switch (choice) {
        case 1:
            userMgmtMenu.showUserManagementMenu();
            break;
        case 2:
            userMgmtMenu.showProfileMenu();
            break;
        case 3:
            problemMenu.showProblemMenu();
            break;
        case 4:
            contestMenu.showContestMenu();
            break;
        case 5:
            handlePing();
            break;
        case 6:
            authMenu.handleLogout();
            break;
        case 0:
            authMenu.handleLogout();
            running_ = false;
            break;
        default:
            break;
    }
}

int TeacherApp::run() {
    ui::ConsoleUI::clearScreen();
    ui::ConsoleUI::printBanner(
        "CODEARENA — TEACHER / INSTRUCTOR CLI (v0.1.0)",
        "Target Server: " + client_.host() + ":" + std::to_string(client_.port()));

    std::string err;
    if (!client_.connectToServer(err)) {
        ui::ConsoleUI::printError("Cannot connect to server: " + err);
        return 1;
    }
    ui::ConsoleUI::printSuccess("Connected to CodeArena server.");

    running_ = true;
    while (running_) {
        if (hasSession()) {
            showAuthenticatedDashboard();
        } else {
            showPreLoginMenu();
        }
    }

    client_.disconnect();
    ui::ConsoleUI::printInfo("Disconnected from CodeArena. Goodbye!");
    return 0;
}

} // namespace codearena::teacher_cli
