#pragma once

#include "database/ActivityLogRepository.hpp"
#include "database/ContestRepository.hpp"
#include "database/ProblemRepository.hpp"
#include "server/AuthMiddleware.hpp"
#include "server/services/ServiceResult.hpp"

#include <optional>
#include <string>
#include <vector>

namespace codearena::server {

class ProblemService {
public:
    ProblemService(
        const db::ProblemRepository& problemRepo,
        const db::ContestRepository& contestRepo,
        const db::ActivityLogRepository& activityRepo);

    ServiceResult createProblem(
        const AuthContext& auth,
        const std::string& title,
        const std::string& statement,
        const std::string& inputFormat,
        const std::string& outputFormat,
        const std::string& constraints,
        const std::string& difficulty,
        const std::vector<std::string>& tags,
        int timeLimitMs,
        int memoryLimitKb) const;

    ServiceResult updateProblem(
        const AuthContext& auth,
        const std::string& problemId,
        const std::optional<std::string>& title,
        const std::optional<std::string>& statement,
        const std::optional<std::string>& inputFormat,
        const std::optional<std::string>& outputFormat,
        const std::optional<std::string>& constraints,
        const std::optional<std::string>& difficulty,
        const std::optional<std::vector<std::string>>& tags,
        const std::optional<int>& timeLimitMs,
        const std::optional<int>& memoryLimitKb) const;

    ServiceResult deleteProblem(
        const AuthContext& auth,
        const std::string& problemId) const;

    ServiceResult listProblems(
        const AuthContext& auth,
        const std::string& difficultyFilter,
        const std::string& tagFilter) const;

    ServiceResult getProblem(
        const AuthContext& auth,
        const std::string& problemId,
        const std::string& contestId) const;

    ServiceResult addTestCase(
        const AuthContext& auth,
        const std::string& problemId,
        const std::string& inputData,
        const std::string& expectedOutput,
        bool isHidden) const;

    ServiceResult listTestCases(
        const AuthContext& auth,
        const std::string& problemId) const;

    ServiceResult deleteTestCase(
        const AuthContext& auth,
        const std::string& problemId,
        const std::string& testCaseId) const;

private:
    const db::ProblemRepository& problemRepo_;
    const db::ContestRepository& contestRepo_;
    const db::ActivityLogRepository& activityRepo_;
};

} // namespace codearena::server
