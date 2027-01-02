#include "teacher_cli/UserMgmtMenu.hpp"

#include "common/ConsoleUI.hpp"
#include "common/ProtocolTypes.hpp"
#include "common/TimeUtils.hpp"
#include "common/models/User.hpp"
#include "platform/TerminalControl.hpp"
#include "teacher_cli/TeacherApp.hpp"

#include <iostream>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

namespace codearena::teacher_cli {

UserMgmtMenu::UserMgmtMenu(TeacherApp& app) : app_(app) {}

void UserMgmtMenu::showUserManagementMenu() {
    while (app_.hasSession()) {
        std::cout << "\n--- User Management ---\n"
                  << "1. List / Filter Users\n"
                  << "2. Create User Account\n"
                  << "3. Suspend / Reactivate User\n"
                  << "4. Reset User Password\n"
                  << "0. Back\n";

        const int choice = ui::ConsoleUI::promptMenuChoice("Select option: ", 0, 4);
        switch (choice) {
            case 1:
                handleListUsers();
                break;
            case 2:
                handleCreateUser();
                break;
            case 3:
                handleSetUserStatus();
                break;
            case 4:
                handleResetUserPassword();
                break;
            case 0:
                return;
            default:
                break;
        }
    }
}

void UserMgmtMenu::showProfileMenu() {
    while (app_.hasSession()) {
        std::cout << "\n--- My Profile & Password ---\n"
                  << "1. View My Profile\n"
                  << "2. Update My Profile\n"
                  << "3. Change My Password\n"
                  << "0. Back\n";

        const int choice = ui::ConsoleUI::promptMenuChoice("Select option: ", 0, 3);
        switch (choice) {
            case 1:
                handleViewMyProfile();
                break;
            case 2:
                handleUpdateMyProfile();
                break;
            case 3:
                handleChangeMyPassword();
                break;
            case 0:
                return;
            default:
                break;
        }
    }
}

void UserMgmtMenu::handleListUsers() {
    std::string roleFilter = TeacherApp::toUpperAscii(
        TeacherApp::trim(ui::ConsoleUI::promptLine("Role filter [ALL/STUDENT/INSTRUCTOR/ADMIN] (Enter=ALL): ")));
    if (roleFilter.empty()) {
        roleFilter = "ALL";
    }
    if (roleFilter != "ALL" && roleFilter != "STUDENT" &&
        roleFilter != "INSTRUCTOR" && roleFilter != "ADMIN") {
        ui::ConsoleUI::printError("Invalid role filter. Use ALL, STUDENT, INSTRUCTOR, or ADMIN.");
        return;
    }

    std::string statusFilter = TeacherApp::toUpperAscii(
        TeacherApp::trim(ui::ConsoleUI::promptLine("Status filter [ALL/ACTIVE/SUSPENDED] (Enter=ALL): ")));
    if (statusFilter.empty()) {
        statusFilter = "ALL";
    }
    if (statusFilter != "ALL" && statusFilter != "ACTIVE" && statusFilter != "SUSPENDED") {
        ui::ConsoleUI::printError("Invalid status filter. Use ALL, ACTIVE, or SUSPENDED.");
        return;
    }

    const std::string search = TeacherApp::trim(ui::ConsoleUI::promptLine("Search text (optional): "));

    const nlohmann::json payload{
        {"roleFilter", roleFilter},
        {"statusFilter", statusFilter},
        {"search", search}
    };

    auto resp = app_.sendAuthorizedRequest(protocol::Action::kUserList, payload);
    if (!resp.has_value()) {
        return;
    }

    if (!resp->isOk()) {
        ui::ConsoleUI::printError("Failed to list users (" + std::to_string(resp->code) +
                                  "): " + resp->message);
        return;
    }

    if (!resp->data.contains("users") || !resp->data["users"].is_array() ||
        resp->data["users"].empty()) {
        ui::ConsoleUI::printInfo("No users matched the filter criteria.");
        return;
    }

    std::vector<std::vector<std::string>> rows;
    rows.reserve(resp->data["users"].size());
    for (const auto& item : resp->data["users"]) {
        if (!item.is_object()) {
            continue;
        }
        const models::User user = models::User::fromJson(item);
        std::string idOrDept;
        if (user.role == models::UserRole::Student) {
            idOrDept = user.studentId.empty() ? "-" : user.studentId;
        } else {
            idOrDept = user.department.empty() ? "-" : user.department;
        }

        rows.push_back({
            user.userId,
            user.username,
            user.fullName,
            models::userRoleToString(user.role),
            idOrDept,
            models::userStatusToString(user.status)
        });
    }

    if (rows.empty()) {
        ui::ConsoleUI::printInfo("No users matched the filter criteria.");
        return;
    }

    ui::ConsoleUI::printTable(
        {"User ID", "Username", "Full Name", "Role", "Student ID / Dept", "Status"},
        rows);
}

void UserMgmtMenu::handleCreateUser() {
    if (!app_.currentUser().has_value()) {
        return;
    }

    models::UserRole targetRole = models::UserRole::Student;
    if (app_.currentUser()->role == models::UserRole::Admin) {
        std::cout << "Select account role:\n"
                  << "1. STUDENT\n"
                  << "2. INSTRUCTOR\n";
        const int roleChoice = ui::ConsoleUI::promptMenuChoice("Role choice: ", 1, 2);
        targetRole = (roleChoice == 2) ? models::UserRole::Instructor : models::UserRole::Student;
    } else {
        ui::ConsoleUI::printInfo("Instructors can create STUDENT accounts.");
    }

    const std::string username = TeacherApp::trim(ui::ConsoleUI::promptLine("Username: "));
    const std::string fullName = TeacherApp::trim(ui::ConsoleUI::promptLine("Full Name: "));
    std::string studentId;
    std::string department;
    if (targetRole == models::UserRole::Student) {
        studentId = TeacherApp::trim(ui::ConsoleUI::promptLine("Student ID: "));
    } else {
        department = TeacherApp::trim(ui::ConsoleUI::promptLine("Department: "));
    }

    const std::string password = platform::readPasswordMasked("Initial Password: ");
    const std::string confirmPassword = platform::readPasswordMasked("Confirm Password: ");

    if (username.empty() || fullName.empty()) {
        ui::ConsoleUI::printError("Username and full name are required.");
        return;
    }
    if (targetRole == models::UserRole::Student && studentId.empty()) {
        ui::ConsoleUI::printError("Student ID is required for STUDENT accounts.");
        return;
    }
    if (targetRole == models::UserRole::Instructor && department.empty()) {
        ui::ConsoleUI::printError("Department is required for INSTRUCTOR accounts.");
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

    const nlohmann::json payload{
        {"username", username},
        {"fullName", fullName},
        {"role", models::userRoleToString(targetRole)},
        {"studentId", studentId},
        {"department", department},
        {"password", password}
    };

    auto resp = app_.sendAuthorizedRequest(protocol::Action::kUserCreate, payload);
    if (!resp.has_value()) {
        return;
    }

    if (resp->isOk()) {
        std::string msg = "User account created.";
        if (resp->data.contains("user") && resp->data["user"].is_object()) {
            const models::User created = models::User::fromJson(resp->data["user"]);
            msg += " ID: " + created.userId + " | Username: " + created.username +
                   " | Role: " + models::userRoleToString(created.role);
        }
        ui::ConsoleUI::printSuccess(msg);
    } else {
        ui::ConsoleUI::printError("Failed to create user (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

void UserMgmtMenu::handleSetUserStatus() {
    const std::string userId = TeacherApp::trim(ui::ConsoleUI::promptLine("Target User ID: "));
    if (userId.empty()) {
        ui::ConsoleUI::printError("User ID is required.");
        return;
    }

    const std::string status = TeacherApp::toUpperAscii(
        TeacherApp::trim(ui::ConsoleUI::promptLine("Desired Status [ACTIVE/SUSPENDED]: ")));
    if (status != "ACTIVE" && status != "SUSPENDED") {
        ui::ConsoleUI::printError("Invalid status. Enter ACTIVE or SUSPENDED.");
        return;
    }

    const nlohmann::json payload{
        {"userId", userId},
        {"status", status}
    };

    auto resp = app_.sendAuthorizedRequest(protocol::Action::kUserSetStatus, payload);
    if (!resp.has_value()) {
        return;
    }

    if (resp->isOk()) {
        const std::string updatedId = resp->data.value("userId", userId);
        const std::string updatedStatus = resp->data.value("status", status);
        const bool sessionsRevoked = resp->data.value("sessionsRevoked", false);
        ui::ConsoleUI::printSuccess(
            "User " + updatedId + " status updated to " + updatedStatus +
            " | Active sessions revoked: " + (sessionsRevoked ? "YES" : "NO"));
    } else {
        ui::ConsoleUI::printError("Failed to update status (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

void UserMgmtMenu::handleResetUserPassword() {
    const std::string userId = TeacherApp::trim(ui::ConsoleUI::promptLine("Target User ID: "));
    if (userId.empty()) {
        ui::ConsoleUI::printError("User ID is required.");
        return;
    }

    const std::string newPassword = platform::readPasswordMasked("New Password: ");
    const std::string confirmPassword = platform::readPasswordMasked("Confirm New Password: ");
    if (newPassword.empty()) {
        ui::ConsoleUI::printError("New password cannot be empty.");
        return;
    }
    if (newPassword != confirmPassword) {
        ui::ConsoleUI::printError("Passwords do not match.");
        return;
    }

    const nlohmann::json payload{
        {"userId", userId},
        {"newPassword", newPassword}
    };

    auto resp = app_.sendAuthorizedRequest(protocol::Action::kUserResetPassword, payload);
    if (!resp.has_value()) {
        return;
    }

    if (resp->isOk()) {
        const std::string updatedId = resp->data.value("userId", userId);
        ui::ConsoleUI::printSuccess("Password reset successfully for user " + updatedId + ".");
    } else {
        ui::ConsoleUI::printError("Failed to reset password (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

void UserMgmtMenu::handleViewMyProfile() {
    auto resp = app_.sendAuthorizedRequest(protocol::Action::kUserGetProfile);
    if (!resp.has_value()) {
        return;
    }

    if (!resp->isOk()) {
        ui::ConsoleUI::printError("Failed to fetch profile (" + std::to_string(resp->code) +
                                  "): " + resp->message);
        return;
    }

    if (!resp->data.contains("user") || !resp->data["user"].is_object()) {
        ui::ConsoleUI::printError("Server returned an incomplete profile response.");
        return;
    }

    const models::User user = models::User::fromJson(resp->data["user"]);
    app_.setCurrentUser(user);

    std::cout << "\n--- My Profile ---\n"
              << "  User ID          : " << user.userId << '\n'
              << "  Username         : " << user.username << '\n'
              << "  Full Name        : " << user.fullName << '\n'
              << "  Role             : " << models::userRoleToString(user.role) << '\n';
    if (!user.studentId.empty()) {
        std::cout << "  Student ID       : " << user.studentId << '\n';
    }
    std::cout << "  Department       : " << (user.department.empty() ? "-" : user.department) << '\n'
              << "  Status           : " << models::userStatusToString(user.status) << '\n'
              << "  Managed Contests : " << user.managedContests.size() << '\n';
    if (user.createdAt > 0) {
        std::cout << "  Created At       : " << TimeUtils::formatLocalDateTime(user.createdAt) << '\n';
    }
    if (user.updatedAt > 0) {
        std::cout << "  Updated At       : " << TimeUtils::formatLocalDateTime(user.updatedAt) << '\n';
    }
}

void UserMgmtMenu::handleUpdateMyProfile() {
    if (!app_.currentUser().has_value()) {
        return;
    }

    const auto& current = *app_.currentUser();
    std::string fullName = TeacherApp::trim(
        ui::ConsoleUI::promptLine("New Full Name (Enter to keep \"" + current.fullName + "\"): "));
    if (fullName.empty()) {
        fullName = current.fullName;
    }

    std::string department = TeacherApp::trim(
        ui::ConsoleUI::promptLine("New Department (Enter to keep \"" + current.department + "\"): "));
    if (department.empty()) {
        department = current.department;
    }

    const nlohmann::json payload{
        {"fullName", fullName},
        {"department", department}
    };

    auto resp = app_.sendAuthorizedRequest(protocol::Action::kUserUpdateProfile, payload);
    if (!resp.has_value()) {
        return;
    }

    if (resp->isOk()) {
        if (resp->data.contains("user") && resp->data["user"].is_object()) {
            app_.setCurrentUser(models::User::fromJson(resp->data["user"]));
        }
        ui::ConsoleUI::printSuccess("Profile updated successfully.");
    } else {
        ui::ConsoleUI::printError("Failed to update profile (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

void UserMgmtMenu::handleChangeMyPassword() {
    const std::string currentPassword = platform::readPasswordMasked("Current Password: ");
    const std::string newPassword = platform::readPasswordMasked("New Password: ");
    const std::string confirmPassword = platform::readPasswordMasked("Confirm New Password: ");

    if (currentPassword.empty() || newPassword.empty()) {
        ui::ConsoleUI::printError("Current and new passwords are required.");
        return;
    }
    if (newPassword != confirmPassword) {
        ui::ConsoleUI::printError("New passwords do not match.");
        return;
    }

    const nlohmann::json payload{
        {"currentPassword", currentPassword},
        {"newPassword", newPassword}
    };

    auto resp = app_.sendAuthorizedRequest(protocol::Action::kUserChangePassword, payload);
    if (!resp.has_value()) {
        return;
    }

    if (resp->isOk()) {
        ui::ConsoleUI::printSuccess("Password changed successfully.");
    } else {
        ui::ConsoleUI::printError("Failed to change password (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

} // namespace codearena::teacher_cli
