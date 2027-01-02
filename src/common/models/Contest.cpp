#include "common/models/Contest.hpp"

#include <algorithm>
#include <utility>

namespace codearena::models {

std::string contestStatusToString(ContestStatus status) {
    switch (status) {
        case ContestStatus::Draft:
            return "DRAFT";
        case ContestStatus::Published:
            return "PUBLISHED";
        case ContestStatus::Ended:
            return "ENDED";
    }
    return "DRAFT";
}

std::optional<ContestStatus> contestStatusFromString(const std::string& value) {
    if (value == "DRAFT") {
        return ContestStatus::Draft;
    }
    if (value == "PUBLISHED") {
        return ContestStatus::Published;
    }
    if (value == "ENDED") {
        return ContestStatus::Ended;
    }
    return std::nullopt;
}

std::string contestPhaseToString(ContestPhase phase) {
    switch (phase) {
        case ContestPhase::Draft:
            return "DRAFT";
        case ContestPhase::Upcoming:
            return "UPCOMING";
        case ContestPhase::Running:
            return "RUNNING";
        case ContestPhase::Ended:
            return "ENDED";
    }
    return "DRAFT";
}

std::optional<ContestPhase> contestPhaseFromString(const std::string& value) {
    if (value == "DRAFT") {
        return ContestPhase::Draft;
    }
    if (value == "UPCOMING") {
        return ContestPhase::Upcoming;
    }
    if (value == "RUNNING") {
        return ContestPhase::Running;
    }
    if (value == "ENDED") {
        return ContestPhase::Ended;
    }
    return std::nullopt;
}

nlohmann::json EnrolledStudent::toJson() const {
    return nlohmann::json{
        {"userId", userId},
        {"studentId", studentId},
        {"username", username},
        {"joinedAt", joinedAt}
    };
}

EnrolledStudent EnrolledStudent::fromJson(const nlohmann::json& j) {
    EnrolledStudent student;
    student.userId = j.value("userId", "");
    student.studentId = j.value("studentId", "");
    student.username = j.value("username", "");
    student.joinedAt = j.value("joinedAt", std::int64_t{0});
    return student;
}

ContestPhase Contest::computePhase(std::int64_t nowUtc) const {
    if (status == ContestStatus::Draft) {
        return ContestPhase::Draft;
    }
    if (status == ContestStatus::Ended || nowUtc > endTime) {
        return ContestPhase::Ended;
    }
    if (nowUtc < startTime) {
        return ContestPhase::Upcoming;
    }
    return ContestPhase::Running;
}

std::int64_t Contest::remainingSeconds(std::int64_t nowUtc) const {
    const ContestPhase phase = computePhase(nowUtc);
    if (phase == ContestPhase::Running) {
        return std::max<std::int64_t>(0, endTime - nowUtc);
    }
    if (phase == ContestPhase::Upcoming) {
        return std::max<std::int64_t>(0, startTime - nowUtc);
    }
    return 0;
}

nlohmann::json Contest::toJson(bool includeEnrolledRoster) const {
    nlohmann::json result{
        {"contestId", contestId},
        {"title", title},
        {"description", description},
        {"createdBy", createdBy},
        {"startTime", startTime},
        {"endTime", endTime},
        {"status", contestStatusToString(status)},
        {"problemIds", problemIds},
        {"allowLateSubmission", allowLateSubmission},
        {"createdAt", createdAt},
        {"updatedAt", updatedAt}
    };

    if (includeEnrolledRoster) {
        nlohmann::json roster = nlohmann::json::array();
        for (const auto& student : enrolledStudents) {
            roster.push_back(student.toJson());
        }
        result["enrolledStudents"] = std::move(roster);
    }

    return result;
}

Contest Contest::fromJson(const nlohmann::json& j) {
    Contest contest;
    contest.contestId = j.value("contestId", "");
    contest.title = j.value("title", "");
    contest.description = j.value("description", "");
    contest.createdBy = j.value("createdBy", "");
    contest.startTime = j.value("startTime", std::int64_t{0});
    contest.endTime = j.value("endTime", std::int64_t{0});
    if (j.contains("status") && j["status"].is_string()) {
        contest.status =
            contestStatusFromString(j["status"].get<std::string>()).value_or(ContestStatus::Draft);
    }
    if (j.contains("problemIds") && j["problemIds"].is_array()) {
        for (const auto& item : j["problemIds"]) {
            if (item.is_string()) {
                contest.problemIds.push_back(item.get<std::string>());
            }
        }
    }
    if (j.contains("enrolledStudents") && j["enrolledStudents"].is_array()) {
        for (const auto& item : j["enrolledStudents"]) {
            if (item.is_object()) {
                contest.enrolledStudents.push_back(EnrolledStudent::fromJson(item));
            }
        }
    }
    contest.allowLateSubmission = j.value("allowLateSubmission", false);
    contest.createdAt = j.value("createdAt", std::int64_t{0});
    contest.updatedAt = j.value("updatedAt", std::int64_t{0});
    return contest;
}

} // namespace codearena::models
