#pragma once

#include "common/models/Contest.hpp"
#include "database/DatabaseManager.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace codearena::db {

class ContestRepository {
public:
    explicit ContestRepository(const DatabaseManager& dbManager);

    // Inserts the contest and adds contestId to the creator's users.managedContests.
    bool insert(const models::Contest& contest, std::string& errorOut, bool& isDuplicateOut) const;

    std::optional<models::Contest> findById(const std::string& contestId) const;
    std::vector<models::Contest> listAll() const;

    bool update(const models::Contest& contest, std::string& errorOut, bool& notFoundOut) const;
    bool remove(const std::string& contestId, std::string& errorOut, bool& notFoundOut) const;

    bool addProblem(
        const std::string& contestId,
        const std::string& problemId,
        std::int64_t updatedAt,
        std::string& errorOut,
        bool& notFoundOut) const;

    bool removeProblem(
        const std::string& contestId,
        const std::string& problemId,
        std::int64_t updatedAt,
        std::string& errorOut,
        bool& notFoundOut) const;

    bool updateStatus(
        const std::string& contestId,
        models::ContestStatus status,
        std::int64_t updatedAt,
        std::string& errorOut,
        bool& notFoundOut) const;

    // Idempotently enrolls a student in contests.enrolledStudents and adds contestId
    // to users.enrolledContests.
    bool enrollStudent(
        const std::string& contestId,
        const models::EnrolledStudent& student,
        std::int64_t updatedAt,
        std::string& errorOut,
        bool& notFoundOut,
        bool& alreadyEnrolledOut) const;

    bool isProblemInActiveContest(const std::string& problemId) const;
    bool hasSubmissions(const std::string& contestId) const;

private:
    const DatabaseManager& dbManager_;
};

} // namespace codearena::db
