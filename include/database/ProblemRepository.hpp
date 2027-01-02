#pragma once

#include "common/models/Problem.hpp"
#include "database/DatabaseManager.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace codearena::db {

class ProblemRepository {
public:
    explicit ProblemRepository(const DatabaseManager& dbManager);

    bool insert(const models::Problem& problem, std::string& errorOut, bool& isDuplicateOut) const;

    std::optional<models::Problem> findById(const std::string& problemId) const;
    std::vector<models::Problem> findByIds(const std::vector<std::string>& problemIds) const;

    std::vector<models::Problem> listProblems(
        const std::string& difficultyFilter = "ALL",
        const std::string& tagFilter = "") const;

    bool update(const models::Problem& problem, std::string& errorOut, bool& notFoundOut) const;
    bool remove(const std::string& problemId, std::string& errorOut, bool& notFoundOut) const;

    bool addTestCase(
        const std::string& problemId,
        const models::TestCase& testCase,
        std::int64_t updatedAt,
        std::string& errorOut,
        bool& notFoundOut) const;

    std::optional<std::vector<models::TestCase>> listTestCases(const std::string& problemId) const;

    bool deleteTestCase(
        const std::string& problemId,
        const std::string& testCaseId,
        std::int64_t updatedAt,
        std::string& errorOut,
        bool& problemNotFoundOut,
        bool& testCaseNotFoundOut) const;

private:
    const DatabaseManager& dbManager_;
};

} // namespace codearena::db
