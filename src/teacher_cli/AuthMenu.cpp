#include "teacher_cli/AuthMenu.hpp"

#include "common/ConsoleUI.hpp"
#include "common/ProtocolTypes.hpp"
#include "common/models/User.hpp"
#include "platform/TerminalControl.hpp"
#include "teacher_cli/TeacherApp.hpp"

#include <iostream>
#include <nlohmann/json.hpp>
#include <string>

namespace codearena::teacher_cli {

AuthMenu::AuthMenu(TeacherApp& app) : app_(app) {}

void AuthMenu::handleRegisterTeacher() {
    std::cout << "\n--- Register as Instructor ---\n";
    const std::string username = TeacherApp::trim(ui::ConsoleUI::promptLine("Username: "));
    const std::string fullName = TeacherApp::trim(ui::ConsoleUI::promptLine("Full Name: "));
    const std::string department = TeacherApp::trim(ui::ConsoleUI::promptLine("Department (e.g., SWE): "));
    const std::string password = platform::readPasswordMasked("Password: ");
    const std::string confirmPassword = platform::readPasswordMasked("Confirm Password: ");
    const std::string inviteCode = platform::readPasswordMasked("Instructor Invite Code: ");

    if (username.empty() || fullName.empty() || department.empty()) {
        ui::ConsoleUI::printError("Username, full name, and department are required.");
        return;
    }
    if (password.empty()) {
        ui::ConsoleUI::printError("Password cannot be empty.");
        return;
    }
    if (password != confirmPassword) {
        ui::ConsoleUI::printError("Passwords do not match.");
        return;
    }
    if (inviteCode.empty()) {
        ui::ConsoleUI::printError("Instructor invite code is required.");
        return;
    }

    const nlohmann::json payload{
        {"username", username},
        {"fullName", fullName},
        {"department", department},
        {"password", password},
        {"inviteCode", inviteCode}
    };

    auto resp = app_.sendRequest(protocol::Action::kAuthRegisterTeacher, payload, false);
    if (!resp.has_value()) {
        return;
    }

    if (resp->isOk()) {
        std::string details = "Instructor account registered.";
        if (resp->data.contains("user") && resp->data["user"].is_object()) {
            const auto user = models::User::fromJson(resp->data["user"]);
            details += " ID: " + user.userId + " | Username: " + user.username;
        }
        ui::ConsoleUI::printSuccess(details);
        return;
    }

    switch (resp->code) {
        case static_cast<int>(protocol::StatusCode::Forbidden):
            ui::ConsoleUI::printError("Registration denied (invalid invite code): " + resp->message);
            break;
        case static_cast<int>(protocol::StatusCode::Conflict):
            ui::ConsoleUI::printError("Account conflict (duplicate username): " + resp->message);
            break;
        case static_cast<int>(protocol::StatusCode::BadRequest):
            ui::ConsoleUI::printError("Validation error: " + resp->message);
            break;
        default:
            ui::ConsoleUI::printError("Registration failed (" + std::to_string(resp->code) +
                                      "): " + resp->message);
            break;
    }
}

void AuthMenu::handleLogin() {
    std::cout << "\n--- Login (Instructor / Admin) ---\n";
    const std::string username = TeacherApp::trim(ui::ConsoleUI::promptLine("Username: "));
    const std::string password = platform::readPasswordMasked("Password: ");

    if (username.empty() || password.empty()) {
        ui::ConsoleUI::printError("Username and password are required.");
        return;
    }

    const nlohmann::json payload{
        {"username", username},
        {"password", password},
        {"clientType", "TEACHER_CLI"}
    };

    auto resp = app_.sendRequest(protocol::Action::kAuthLogin, payload, false);
    if (!resp.has_value()) {
        return;
    }

    if (!resp->isOk()) {
        ui::ConsoleUI::printError("Login failed (" + std::to_string(resp->code) +
                                  "): " + resp->message);
        return;
    }

    const std::string token = resp->data.value("token", "");
    if (token.empty() || !resp->data.contains("user") || !resp->data["user"].is_object()) {
        ui::ConsoleUI::printError("Server returned an incomplete login response.");
        return;
    }

    const models::User user = models::User::fromJson(resp->data["user"]);
    app_.setSession(token, user);
    ui::ConsoleUI::printSuccess("Logged in as " + user.username +
                                " (" + models::userRoleToString(user.role) + ").");
}

void AuthMenu::handleLogout() {
    if (!app_.hasSession()) {
        return;
    }

    auto resp = app_.sendRequest(protocol::Action::kAuthLogout, nlohmann::json::object(), true);
    app_.clearSession();

    if (resp.has_value() && resp->isOk()) {
        ui::ConsoleUI::printSuccess("Logged out successfully.");
    } else if (resp.has_value()) {
        ui::ConsoleUI::printWarning("Local session cleared (" + resp->message + ").");
    } else {
        ui::ConsoleUI::printInfo("Local session cleared.");
    }
}

} // namespace codearena::teacher_cli
