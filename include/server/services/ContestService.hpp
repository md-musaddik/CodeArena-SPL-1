#pragma once

#include "database/ActivityLogRepository.hpp"
#include "database/ContestRepository.hpp"
#include "database/ProblemRepository.hpp"
#include "server/AuthMiddleware.hpp"
#include "server/services/ServiceResult.hpp"

#include <cstdint>
#include <optional>
#include <string>

namespace codearena::server {

class ContestService {
public:
    ContestService(
        const db::ContestRepository& contestRepo,
        const db::ProblemRepository& problemRepo,
        const db::ActivityLogRepository& activityRepo);

    ServiceResult createContest(
        const AuthContext& auth,
        const std::string& title,
        const std::string& description,
        std::int64_t startTime,
        std::int64_t endTime,
        const std::string& status,
        bool allowLateSubmission) const;

    ServiceResult updateContest(
        const AuthContext& auth,
        const std::string& contestId,
        const std::optional<std::string>& title,
        const std::optional<std::string>& description,
        const std::optional<std::int64_t>& startTime,
        const std::optional<std::int64_t>& endTime,
        const std::optional<bool>& allowLateSubmission) const;

    ServiceResult deleteContest(
        const AuthContext& auth,
        const std::string& contestId) const;

    ServiceResult addProblem(
        const AuthContext& auth,
        const std::string& contestId,
        const std::string& problemId) const;

    ServiceResult removeProblem(
        const AuthContext& auth,
        const std::string& contestId,
        const std::string& problemId) const;

    ServiceResult updateStatus(
        const AuthContext& auth,
        const std::string& contestId,
        const std::string& status) const;

    ServiceResult listContests(const AuthContext& auth) const;

    ServiceResult getContest(
        const AuthContext& auth,
        const std::string& contestId) const;

    ServiceResult joinContest(
        const AuthContext& auth,
        const std::string& contestId) const;

    ServiceResult getContestProblems(
        const AuthContext& auth,
        const std::string& contestId) const;

private:
    const db::ContestRepository& contestRepo_;
    const db::ProblemRepository& problemRepo_;
    const db::ActivityLogRepository& activityRepo_;
};

} // namespace codearena::server
