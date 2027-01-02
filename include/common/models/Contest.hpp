#pragma once

#include <cstdint>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

namespace codearena::models {

enum class ContestStatus {
    Draft,
    Published,
    Ended
};

enum class ContestPhase {
    Draft,
    Upcoming,
    Running,
    Ended
};

std::string contestStatusToString(ContestStatus status);
std::optional<ContestStatus> contestStatusFromString(const std::string& value);

std::string contestPhaseToString(ContestPhase phase);
std::optional<ContestPhase> contestPhaseFromString(const std::string& value);

struct EnrolledStudent {
    std::string userId;
    std::string studentId;
    std::string username;
    std::int64_t joinedAt = 0;

    nlohmann::json toJson() const;
    static EnrolledStudent fromJson(const nlohmann::json& j);
};

struct Contest {
    std::string contestId;
    std::string title;
    std::string description;
    std::string createdBy;
    std::int64_t startTime = 0;
    std::int64_t endTime = 0;
    ContestStatus status = ContestStatus::Draft;
    std::vector<std::string> problemIds;
    std::vector<EnrolledStudent> enrolledStudents;
    bool allowLateSubmission = false;
    std::int64_t createdAt = 0;
    std::int64_t updatedAt = 0;

    ContestPhase computePhase(std::int64_t nowUtc) const;
    std::int64_t remainingSeconds(std::int64_t nowUtc) const;

    nlohmann::json toJson(bool includeEnrolledRoster = false) const;
    static Contest fromJson(const nlohmann::json& j);
};

} // namespace codearena::models
