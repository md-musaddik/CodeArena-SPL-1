#include "teacher_cli/ContestMenu.hpp"

#include "common/ConsoleUI.hpp"
#include "common/ProtocolTypes.hpp"
#include "common/TimeUtils.hpp"
#include "common/models/Contest.hpp"
#include "teacher_cli/TeacherApp.hpp"

#include <iostream>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

namespace codearena::teacher_cli {

namespace {

bool confirmAction(const std::string& prompt) {
    const std::string ans = TeacherApp::toUpperAscii(
        TeacherApp::trim(ui::ConsoleUI::promptLine(prompt + " [y/N]: ")));
    return ans == "Y" || ans == "YES";
}

std::optional<std::int64_t> promptLocalDateTimeUtc(const std::string& prompt) {
    const std::string raw = TeacherApp::trim(ui::ConsoleUI::promptLine(prompt));
    if (raw.empty()) {
        return std::nullopt;
    }
    return TimeUtils::parseLocalDateTime(raw);
}

std::string joinStrings(const std::vector<std::string>& items) {
    std::string out;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i > 0) {
            out += ", ";
        }
        out += items[i];
    }
    return out;
}

} // namespace

ContestMenu::ContestMenu(TeacherApp& app) : app_(app) {}

void ContestMenu::showContestMenu() {
    while (app_.hasSession()) {
        std::cout << "\n--- Contest Management ---\n"
                  << "1. List Contests\n"
                  << "2. View Contest Overview & Enrolled Students\n"
                  << "3. Create Contest\n"
                  << "4. Update Contest\n"
                  << "5. Delete Contest\n"
                  << "6. Attach Problem to Contest\n"
                  << "7. Remove Problem from Contest\n"
                  << "8. Update Contest Status (DRAFT / PUBLISHED / ENDED)\n"
                  << "0. Back\n";

        const int choice = ui::ConsoleUI::promptMenuChoice("Select option: ", 0, 8);
        switch (choice) {
            case 1:
                handleListContests();
                break;
            case 2:
                handleViewContest();
                break;
            case 3:
                handleCreateContest();
                break;
            case 4:
                handleUpdateContest();
                break;
            case 5:
                handleDeleteContest();
                break;
            case 6:
                handleAttachProblem();
                break;
            case 7:
                handleRemoveProblem();
                break;
            case 8:
                handleUpdateStatus();
                break;
            case 0:
                return;
            default:
                break;
        }
    }
}

void ContestMenu::handleListContests() {
    auto resp = app_.sendAuthorizedRequest(protocol::Action::kContestList);
    if (!resp.has_value()) {
        return;
    }
    if (!resp->isOk()) {
        ui::ConsoleUI::printError("Failed to list contests (" + std::to_string(resp->code) +
                                  "): " + resp->message);
        return;
    }

    const std::int64_t serverTimeUtc = resp->data.value("serverTimeUtc", std::int64_t{0});
    if (serverTimeUtc > 0) {
        ui::ConsoleUI::printInfo("Server Time (local): " + TimeUtils::formatLocalDateTime(serverTimeUtc));
    }

    if (!resp->data.contains("contests") || !resp->data["contests"].is_array() ||
        resp->data["contests"].empty()) {
        ui::ConsoleUI::printInfo("No contests found.");
        return;
    }

    std::vector<std::vector<std::string>> rows;
    for (const auto& item : resp->data["contests"]) {
        if (!item.is_object()) {
            continue;
        }
        const std::string contestId = item.value("contestId", "");
        const std::string title = item.value("title", "");
        const std::string status = item.value("status", "DRAFT");
        const std::string phase = item.value("phase", "DRAFT");
        const auto startTime = item.value("startTime", std::int64_t{0});
        const auto endTime = item.value("endTime", std::int64_t{0});
        const auto remaining = item.value("remainingSeconds", std::int64_t{0});
        const int problemCount = item.value("problemCount", 0);
        const int enrolledCount = item.value("enrolledCount", 0);

        rows.push_back({
            contestId,
            title,
            status,
            phase,
            TimeUtils::formatLocalDateTime(startTime),
            TimeUtils::formatLocalDateTime(endTime),
            TimeUtils::formatCountdown(remaining),
            std::to_string(problemCount),
            std::to_string(enrolledCount)
        });
    }

    ui::ConsoleUI::printTable(
        {"Contest ID", "Title", "Status", "Phase", "Start (Local)", "End (Local)", "Countdown", "Problems", "Enrolled"},
        rows);
}

void ContestMenu::handleViewContest() {
    const std::string contestId = TeacherApp::trim(ui::ConsoleUI::promptLine("Contest ID: "));
    if (contestId.empty()) {
        ui::ConsoleUI::printError("Contest ID is required.");
        return;
    }

    auto resp = app_.sendAuthorizedRequest(
        protocol::Action::kContestGet,
        nlohmann::json{{"contestId", contestId}});
    if (!resp.has_value()) {
        return;
    }
    if (!resp->isOk()) {
        ui::ConsoleUI::printError("Failed to fetch contest (" + std::to_string(resp->code) +
                                  "): " + resp->message);
        return;
    }
    if (!resp->data.contains("contest") || !resp->data["contest"].is_object()) {
        ui::ConsoleUI::printError("Server returned an incomplete contest response.");
        return;
    }

    const auto& cJson = resp->data["contest"];
    const models::Contest contest = models::Contest::fromJson(cJson);
    const std::int64_t serverTimeUtc = resp->data.value("serverTimeUtc", TimeUtils::nowUtcEpoch());
    const std::string phase = cJson.value(
        "phase",
        models::contestPhaseToString(contest.computePhase(serverTimeUtc)));
    const std::int64_t remaining = cJson.value(
        "remainingSeconds",
        contest.remainingSeconds(serverTimeUtc));

    std::cout << "\n--- Contest " << contest.contestId << " ---\n"
              << "  Title            : " << contest.title << '\n'
              << "  Description      : " << (contest.description.empty() ? "-" : contest.description) << '\n'
              << "  Created By       : " << contest.createdBy << '\n'
              << "  Status           : " << models::contestStatusToString(contest.status) << '\n'
              << "  Live Phase       : " << phase << '\n'
              << "  Start (Local)    : " << TimeUtils::formatLocalDateTime(contest.startTime) << '\n'
              << "  End (Local)      : " << TimeUtils::formatLocalDateTime(contest.endTime) << '\n'
              << "  Countdown        : " << TimeUtils::formatCountdown(remaining) << '\n'
              << "  Late Submissions : " << (contest.allowLateSubmission ? "ALLOWED" : "DISABLED") << '\n'
              << "  Problems (" << contest.problemIds.size() << ")     : "
              << (contest.problemIds.empty() ? "(none)" : joinStrings(contest.problemIds)) << '\n'
              << "  Enrolled Students: " << contest.enrolledStudents.size() << '\n';

    if (!contest.enrolledStudents.empty()) {
        std::cout << "\nEnrolled Roster:\n";
        std::vector<std::vector<std::string>> rows;
        for (const auto& s : contest.enrolledStudents) {
            rows.push_back({
                s.userId,
                s.studentId.empty() ? "-" : s.studentId,
                s.username,
                TimeUtils::formatLocalDateTime(s.joinedAt)
            });
        }
        ui::ConsoleUI::printTable(
            {"User ID", "Student ID", "Username", "Joined (Local)"},
            rows);
    }
}

void ContestMenu::handleCreateContest() {
    std::cout << "\n--- Create Contest ---\n";
    const std::string title = TeacherApp::trim(ui::ConsoleUI::promptLine("Title: "));
    if (title.empty()) {
        ui::ConsoleUI::printError("Title is required.");
        return;
    }

    const std::string description = TeacherApp::trim(ui::ConsoleUI::promptLine("Description (optional): "));
    const auto startOpt = promptLocalDateTimeUtc("Start Time (local, YYYY-MM-DD HH:MM): ");
    if (!startOpt.has_value()) {
        ui::ConsoleUI::printError("Invalid start time format. Use YYYY-MM-DD HH:MM.");
        return;
    }

    const auto endOpt = promptLocalDateTimeUtc("End Time (local, YYYY-MM-DD HH:MM): ");
    if (!endOpt.has_value()) {
        ui::ConsoleUI::printError("Invalid end time format. Use YYYY-MM-DD HH:MM.");
        return;
    }

    if (*endOpt <= *startOpt) {
        ui::ConsoleUI::printError("End time must be strictly after start time.");
        return;
    }

    std::string status = TeacherApp::toUpperAscii(
        TeacherApp::trim(ui::ConsoleUI::promptLine("Initial Status [DRAFT/PUBLISHED/ENDED] (Enter=DRAFT): ")));
    if (status.empty()) {
        status = "DRAFT";
    }
    if (!models::contestStatusFromString(status).has_value()) {
        ui::ConsoleUI::printError("Invalid status. Use DRAFT, PUBLISHED, or ENDED.");
        return;
    }

    const bool allowLate = confirmAction("Allow late submissions?");

    const nlohmann::json payload{
        {"title", title},
        {"description", description},
        {"startTime", *startOpt},
        {"endTime", *endOpt},
        {"status", status},
        {"allowLateSubmission", allowLate}
    };

    auto resp = app_.sendAuthorizedRequest(protocol::Action::kContestCreate, payload);
    if (!resp.has_value()) {
        return;
    }
    if (resp->isOk()) {
        std::string msg = "Contest created.";
        if (resp->data.contains("contest") && resp->data["contest"].is_object()) {
            const auto created = models::Contest::fromJson(resp->data["contest"]);
            msg += " ID: " + created.contestId + " | Title: " + created.title +
                   " | Status: " + models::contestStatusToString(created.status);
        }
        ui::ConsoleUI::printSuccess(msg);
    } else {
        ui::ConsoleUI::printError("Failed to create contest (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

void ContestMenu::handleUpdateContest() {
    const std::string contestId = TeacherApp::trim(ui::ConsoleUI::promptLine("Contest ID to update: "));
    if (contestId.empty()) {
        ui::ConsoleUI::printError("Contest ID is required.");
        return;
    }

    auto fetchResp = app_.sendAuthorizedRequest(
        protocol::Action::kContestGet,
        nlohmann::json{{"contestId", contestId}});
    if (!fetchResp.has_value()) {
        return;
    }
    if (!fetchResp->isOk() || !fetchResp->data.contains("contest") ||
        !fetchResp->data["contest"].is_object()) {
        ui::ConsoleUI::printError("Failed to load contest (" + std::to_string(fetchResp->code) +
                                  "): " + fetchResp->message);
        return;
    }

    const models::Contest current = models::Contest::fromJson(fetchResp->data["contest"]);

    std::string title = TeacherApp::trim(
        ui::ConsoleUI::promptLine("Title (Enter to keep \"" + current.title + "\"): "));
    if (title.empty()) {
        title = current.title;
    }

    std::string description = TeacherApp::trim(
        ui::ConsoleUI::promptLine("Description (Enter to keep current): "));
    if (description.empty()) {
        description = current.description;
    }

    std::int64_t startTime = current.startTime;
    const std::string rawStart = TeacherApp::trim(ui::ConsoleUI::promptLine(
        "Start Time YYYY-MM-DD HH:MM (Enter to keep " +
        TimeUtils::formatLocalDateTime(current.startTime) + "): "));
    if (!rawStart.empty()) {
        const auto parsed = TimeUtils::parseLocalDateTime(rawStart);
        if (!parsed.has_value()) {
            ui::ConsoleUI::printError("Invalid start time format. Use YYYY-MM-DD HH:MM.");
            return;
        }
        startTime = *parsed;
    }

    std::int64_t endTime = current.endTime;
    const std::string rawEnd = TeacherApp::trim(ui::ConsoleUI::promptLine(
        "End Time YYYY-MM-DD HH:MM (Enter to keep " +
        TimeUtils::formatLocalDateTime(current.endTime) + "): "));
    if (!rawEnd.empty()) {
        const auto parsed = TimeUtils::parseLocalDateTime(rawEnd);
        if (!parsed.has_value()) {
            ui::ConsoleUI::printError("Invalid end time format. Use YYYY-MM-DD HH:MM.");
            return;
        }
        endTime = *parsed;
    }

    if (endTime <= startTime) {
        ui::ConsoleUI::printError("End time must be strictly after start time.");
        return;
    }

    bool allowLate = current.allowLateSubmission;
    const std::string rawLate = TeacherApp::toUpperAscii(TeacherApp::trim(ui::ConsoleUI::promptLine(
        "Allow late submissions [y/N] (Enter to keep " +
        std::string(current.allowLateSubmission ? "YES" : "NO") + "): ")));
    if (rawLate == "Y" || rawLate == "YES") {
        allowLate = true;
    } else if (rawLate == "N" || rawLate == "NO") {
        allowLate = false;
    }

    const nlohmann::json payload{
        {"contestId", contestId},
        {"title", title},
        {"description", description},
        {"startTime", startTime},
        {"endTime", endTime},
        {"allowLateSubmission", allowLate}
    };

    auto resp = app_.sendAuthorizedRequest(protocol::Action::kContestUpdate, payload);
    if (!resp.has_value()) {
        return;
    }
    if (resp->isOk()) {
        ui::ConsoleUI::printSuccess("Contest " + contestId + " updated successfully.");
    } else {
        ui::ConsoleUI::printError("Failed to update contest (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

void ContestMenu::handleDeleteContest() {
    const std::string contestId = TeacherApp::trim(ui::ConsoleUI::promptLine("Contest ID to delete: "));
    if (contestId.empty()) {
        ui::ConsoleUI::printError("Contest ID is required.");
        return;
    }
    if (!confirmAction("Delete contest " + contestId + "?")) {
        ui::ConsoleUI::printInfo("Deletion cancelled.");
        return;
    }

    auto resp = app_.sendAuthorizedRequest(
        protocol::Action::kContestDelete,
        nlohmann::json{{"contestId", contestId}});
    if (!resp.has_value()) {
        return;
    }
    if (resp->isOk()) {
        ui::ConsoleUI::printSuccess("Contest " + contestId + " deleted.");
    } else if (resp->code == static_cast<int>(protocol::StatusCode::Conflict)) {
        ui::ConsoleUI::printError("Conflict (409): " + resp->message);
    } else {
        ui::ConsoleUI::printError("Failed to delete contest (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

void ContestMenu::handleAttachProblem() {
    const std::string contestId = TeacherApp::trim(ui::ConsoleUI::promptLine("Contest ID: "));
    const std::string problemId = TeacherApp::trim(ui::ConsoleUI::promptLine("Problem ID to attach: "));
    if (contestId.empty() || problemId.empty()) {
        ui::ConsoleUI::printError("Contest ID and Problem ID are required.");
        return;
    }

    auto resp = app_.sendAuthorizedRequest(
        protocol::Action::kContestAddProblem,
        nlohmann::json{{"contestId", contestId}, {"problemId", problemId}});
    if (!resp.has_value()) {
        return;
    }
    if (resp->isOk()) {
        ui::ConsoleUI::printSuccess(
            "Attached problem " + problemId + " to contest " + contestId + ".");
    } else {
        ui::ConsoleUI::printError("Failed to attach problem (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

void ContestMenu::handleRemoveProblem() {
    const std::string contestId = TeacherApp::trim(ui::ConsoleUI::promptLine("Contest ID: "));
    const std::string problemId = TeacherApp::trim(ui::ConsoleUI::promptLine("Problem ID to remove: "));
    if (contestId.empty() || problemId.empty()) {
        ui::ConsoleUI::printError("Contest ID and Problem ID are required.");
        return;
    }

    auto resp = app_.sendAuthorizedRequest(
        protocol::Action::kContestRemoveProblem,
        nlohmann::json{{"contestId", contestId}, {"problemId", problemId}});
    if (!resp.has_value()) {
        return;
    }
    if (resp->isOk()) {
        ui::ConsoleUI::printSuccess(
            "Removed problem " + problemId + " from contest " + contestId + ".");
    } else {
        ui::ConsoleUI::printError("Failed to remove problem (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

void ContestMenu::handleUpdateStatus() {
    const std::string contestId = TeacherApp::trim(ui::ConsoleUI::promptLine("Contest ID: "));
    if (contestId.empty()) {
        ui::ConsoleUI::printError("Contest ID is required.");
        return;
    }

    std::cout << "Select new status:\n"
              << "1. DRAFT\n"
              << "2. PUBLISHED\n"
              << "3. ENDED\n";
    const int choice = ui::ConsoleUI::promptMenuChoice("Select status: ", 1, 3);
    std::string status = "DRAFT";
    if (choice == 2) {
        status = "PUBLISHED";
    } else if (choice == 3) {
        status = "ENDED";
    }

    auto resp = app_.sendAuthorizedRequest(
        protocol::Action::kContestUpdateStatus,
        nlohmann::json{{"contestId", contestId}, {"status", status}});
    if (!resp.has_value()) {
        return;
    }
    if (resp->isOk()) {
        const std::string newStatus = resp->data.value("status", status);
        const std::string phase = resp->data.value("phase", newStatus);
        ui::ConsoleUI::printSuccess(
            "Contest " + contestId + " updated | Status: " + newStatus + " | Live Phase: " + phase);
    } else {
        ui::ConsoleUI::printError("Failed to update contest status (" + std::to_string(resp->code) +
                                  "): " + resp->message);
    }
}

} // namespace codearena::teacher_cli
