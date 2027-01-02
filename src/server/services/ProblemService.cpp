#include "server/services/ProblemService.hpp"

#include "common/IdGenerator.hpp"
#include "common/TimeUtils.hpp"
#include "common/models/Contest.hpp"
#include "common/models/Problem.hpp"

#include <algorithm>
#include <cctype>
#include <unordered_set>
#include <utility>

namespace codearena::server {

namespace {

constexpr std::size_t kMaxStatementBytes = 64U * 1024U;
constexpr std::size_t kMaxFieldBytes = 16U * 1024U;
constexpr std::size_t kMaxTestDataBytes = 1024U * 1024U; // 1 MiB per test case field
constexpr std::size_t kMaxTags = 20U;
constexpr std::size_t kMaxTagLength = 32U;
constexpr int kMinTimeLimitMs = 100;
constexpr int kMaxTimeLimitMs = 15000;
constexpr int kMinMemoryLimitKb = 16384;
constexpr int kMaxMemoryLimitKb = 1048576;

std::string trim(const std::string& input) {
    const std::size_t start = input.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    const std::size_t end = input.find_last_not_of(" \t\r\n");
    return input.substr(start, end - start + 1);
}

std::string toUpperAscii(const std::string& input) {
    std::string out = input;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });
    return out;
}

std::string toLowerAscii(const std::string& input) {
    std::string out = input;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

bool normalizeTags(
    const std::vector<std::string>& rawTags,
    std::vector<std::string>& outTags,
    std::string& errorOut) {
    outTags.clear();
    std::unordered_set<std::string> seenLower;
    for (const auto& raw : rawTags) {
        const std::string cleaned = trim(raw);
        if (cleaned.empty()) {
            continue;
        }
        if (cleaned.size() > kMaxTagLength) {
            errorOut = "Each tag must be at most 32 characters";
            return false;
        }
        const std::string lower = toLowerAscii(cleaned);
        if (seenLower.insert(lower).second) {
            outTags.push_back(cleaned);
        }
        if (outTags.size() > kMaxTags) {
            errorOut = "At most 20 tags are allowed per problem";
            return false;
        }
    }
    return true;
}

bool canModifyProblem(const AuthContext& auth, const models::Problem& problem) {
    return auth.user.role == "ADMIN" || problem.createdBy == auth.user.userId;
}

bool isStudentEnrolledIn(const models::Contest& contest, const std::string& userId) {
    return std::any_of(
        contest.enrolledStudents.begin(),
        contest.enrolledStudents.end(),
        [&userId](const models::EnrolledStudent& s) {
            return s.userId == userId;
        });
}

bool validateProblemTextFields(
    const std::string& title,
    const std::string& statement,
    const std::string& inputFormat,
    const std::string& outputFormat,
    const std::string& constraints,
    int timeLimitMs,
    int memoryLimitKb,
    std::string& errorOut) {
    if (title.size() < 2 || title.size() > 120) {
        errorOut = "Invalid title: must be 2-120 characters";
        return false;
    }
    if (statement.empty() || statement.size() > kMaxStatementBytes) {
        errorOut = "Invalid statement: required and must be at most 64 KiB";
        return false;
    }
    if (inputFormat.size() > kMaxFieldBytes ||
        outputFormat.size() > kMaxFieldBytes ||
        constraints.size() > kMaxFieldBytes) {
        errorOut = "inputFormat, outputFormat, and constraints must each be at most 16 KiB";
        return false;
    }
    if (timeLimitMs < kMinTimeLimitMs || timeLimitMs > kMaxTimeLimitMs) {
        errorOut = "Invalid timeLimitMs: must be between 100 and 15000";
        return false;
    }
    if (memoryLimitKb < kMinMemoryLimitKb || memoryLimitKb > kMaxMemoryLimitKb) {
        errorOut = "Invalid memoryLimitKb: must be between 16384 and 1048576";
        return false;
    }
    return true;
}

} // namespace

ProblemService::ProblemService(
    const db::ProblemRepository& problemRepo,
    const db::ContestRepository& contestRepo,
    const db::ActivityLogRepository& activityRepo)
    : problemRepo_(problemRepo),
      contestRepo_(contestRepo),
      activityRepo_(activityRepo) {}

ServiceResult ProblemService::createProblem(
    const AuthContext& auth,
    const std::string& rawTitle,
    const std::string& rawStatement,
    const std::string& rawInputFormat,
    const std::string& rawOutputFormat,
    const std::string& rawConstraints,
    const std::string& rawDifficulty,
    const std::vector<std::string>& rawTags,
    int timeLimitMs,
    int memoryLimitKb) const {
    const std::string title = trim(rawTitle);
    const std::string statement = trim(rawStatement);
    const std::string inputFormat = trim(rawInputFormat);
    const std::string outputFormat = trim(rawOutputFormat);
    const std::string constraints = trim(rawConstraints);

    const std::string diffStr = rawDifficulty.empty() ? "EASY" : toUpperAscii(trim(rawDifficulty));
    const auto parsedDiff = models::difficultyFromString(diffStr);
    if (!parsedDiff.has_value()) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid difficulty: must be EASY, MEDIUM, or HARD");
    }

    std::string valErr;
    if (!validateProblemTextFields(
            title, statement, inputFormat, outputFormat, constraints,
            timeLimitMs, memoryLimitKb, valErr)) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, valErr);
    }

    std::vector<std::string> tags;
    if (!normalizeTags(rawTags, tags, valErr)) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, valErr);
    }

    const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
    models::Problem problem;
    problem.problemId = IdGenerator::generate("P");
    problem.title = title;
    problem.statement = statement;
    problem.inputFormat = inputFormat;
    problem.outputFormat = outputFormat;
    problem.constraints = constraints;
    problem.difficulty = *parsedDiff;
    problem.tags = std::move(tags);
    problem.timeLimitMs = timeLimitMs;
    problem.memoryLimitKb = memoryLimitKb;
    problem.createdBy = auth.user.userId;
    problem.createdAt = nowUtc;
    problem.updatedAt = nowUtc;

    std::string dbErr;
    bool isDup = false;
    if (!problemRepo_.insert(problem, dbErr, isDup)) {
        return ServiceResult::failure(
            isDup ? protocol::StatusCode::Conflict : protocol::StatusCode::InternalError,
            dbErr);
    }

    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "PROBLEM_CREATED",
        "Created problem " + problem.problemId + " (" + problem.title + ")");

    return ServiceResult::created(
        "Problem created successfully",
        nlohmann::json{{"problem", problem.toJson(true)}});
}

ServiceResult ProblemService::updateProblem(
    const AuthContext& auth,
    const std::string& rawProblemId,
    const std::optional<std::string>& rawTitle,
    const std::optional<std::string>& rawStatement,
    const std::optional<std::string>& rawInputFormat,
    const std::optional<std::string>& rawOutputFormat,
    const std::optional<std::string>& rawConstraints,
    const std::optional<std::string>& rawDifficulty,
    const std::optional<std::vector<std::string>>& rawTags,
    const std::optional<int>& timeLimitMs,
    const std::optional<int>& memoryLimitKb) const {
    const std::string problemId = trim(rawProblemId);
    if (problemId.empty()) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, "problemId is required");
    }

    auto existingOpt = problemRepo_.findById(problemId);
    if (!existingOpt.has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Problem not found");
    }
    if (!canModifyProblem(auth, *existingOpt)) {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Only the problem owner or ADMIN may update this problem");
    }

    models::Problem updated = *existingOpt;
    if (rawTitle.has_value()) {
        updated.title = trim(*rawTitle);
    }
    if (rawStatement.has_value()) {
        updated.statement = trim(*rawStatement);
    }
    if (rawInputFormat.has_value()) {
        updated.inputFormat = trim(*rawInputFormat);
    }
    if (rawOutputFormat.has_value()) {
        updated.outputFormat = trim(*rawOutputFormat);
    }
    if (rawConstraints.has_value()) {
        updated.constraints = trim(*rawConstraints);
    }
    if (rawDifficulty.has_value()) {
        const auto parsedDiff = models::difficultyFromString(toUpperAscii(trim(*rawDifficulty)));
        if (!parsedDiff.has_value()) {
            return ServiceResult::failure(
                protocol::StatusCode::BadRequest,
                "Invalid difficulty: must be EASY, MEDIUM, or HARD");
        }
        updated.difficulty = *parsedDiff;
    }
    if (rawTags.has_value()) {
        std::string tagErr;
        if (!normalizeTags(*rawTags, updated.tags, tagErr)) {
            return ServiceResult::failure(protocol::StatusCode::BadRequest, tagErr);
        }
    }
    if (timeLimitMs.has_value()) {
        updated.timeLimitMs = *timeLimitMs;
    }
    if (memoryLimitKb.has_value()) {
        updated.memoryLimitKb = *memoryLimitKb;
    }

    std::string valErr;
    if (!validateProblemTextFields(
            updated.title, updated.statement, updated.inputFormat, updated.outputFormat,
            updated.constraints, updated.timeLimitMs, updated.memoryLimitKb, valErr)) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, valErr);
    }

    updated.updatedAt = TimeUtils::nowUtcEpoch();

    std::string dbErr;
    bool notFound = false;
    if (!problemRepo_.update(updated, dbErr, notFound)) {
        return ServiceResult::failure(
            notFound ? protocol::StatusCode::NotFound : protocol::StatusCode::InternalError,
            dbErr);
    }

    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "PROBLEM_UPDATED",
        "Updated problem " + updated.problemId);

    return ServiceResult::ok(
        "Problem updated successfully",
        nlohmann::json{{"problem", updated.toJson(true)}});
}

ServiceResult ProblemService::deleteProblem(
    const AuthContext& auth,
    const std::string& rawProblemId) const {
    const std::string problemId = trim(rawProblemId);
    if (problemId.empty()) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, "problemId is required");
    }

    auto existingOpt = problemRepo_.findById(problemId);
    if (!existingOpt.has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Problem not found");
    }
    if (!canModifyProblem(auth, *existingOpt)) {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Only the problem owner or ADMIN may delete this problem");
    }

    if (contestRepo_.isProblemInActiveContest(problemId)) {
        return ServiceResult::failure(
            protocol::StatusCode::Conflict,
            "Cannot delete problem attached to a PUBLISHED contest");
    }

    std::string dbErr;
    bool notFound = false;
    if (!problemRepo_.remove(problemId, dbErr, notFound)) {
        return ServiceResult::failure(
            notFound ? protocol::StatusCode::NotFound : protocol::StatusCode::InternalError,
            dbErr);
    }

    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "PROBLEM_DELETED",
        "Deleted problem " + problemId);

    return ServiceResult::ok(
        "Problem deleted successfully",
        nlohmann::json{{"deleted", true}, {"problemId", problemId}});
}

ServiceResult ProblemService::listProblems(
    const AuthContext& /*auth*/,
    const std::string& rawDifficultyFilter,
    const std::string& rawTagFilter) const {
    const std::string diffFilter =
        rawDifficultyFilter.empty() ? "ALL" : toUpperAscii(trim(rawDifficultyFilter));
    if (diffFilter != "ALL" && diffFilter != "EASY" &&
        diffFilter != "MEDIUM" && diffFilter != "HARD") {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid difficulty filter: must be ALL, EASY, MEDIUM, or HARD");
    }

    const auto problems = problemRepo_.listProblems(diffFilter, trim(rawTagFilter));
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& p : problems) {
        arr.push_back(nlohmann::json{
            {"problemId", p.problemId},
            {"title", p.title},
            {"difficulty", models::difficultyToString(p.difficulty)},
            {"tags", p.tags},
            {"timeLimitMs", p.timeLimitMs},
            {"memoryLimitKb", p.memoryLimitKb},
            {"publicTestCount", p.publicTestCount},
            {"hiddenTestCount", p.hiddenTestCount},
            {"createdBy", p.createdBy}
        });
    }

    return ServiceResult::ok(
        "Problems retrieved",
        nlohmann::json{{"problems", std::move(arr)}});
}

ServiceResult ProblemService::getProblem(
    const AuthContext& auth,
    const std::string& rawProblemId,
    const std::string& rawContestId) const {
    const std::string problemId = trim(rawProblemId);
    if (problemId.empty()) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, "problemId is required");
    }

    const bool isStudent = (auth.user.role == "STUDENT");
    if (isStudent) {
        const std::string contestId = trim(rawContestId);
        if (contestId.empty()) {
            return ServiceResult::failure(
                protocol::StatusCode::BadRequest,
                "contestId is required for student problem access");
        }

        auto contestOpt = contestRepo_.findById(contestId);
        if (!contestOpt.has_value() || contestOpt->status == models::ContestStatus::Draft) {
            return ServiceResult::failure(protocol::StatusCode::NotFound, "Contest not found");
        }

        const bool inContest = std::find(
            contestOpt->problemIds.begin(),
            contestOpt->problemIds.end(),
            problemId) != contestOpt->problemIds.end();
        if (!inContest) {
            return ServiceResult::failure(
                protocol::StatusCode::NotFound,
                "Problem not found in the specified contest");
        }

        if (!isStudentEnrolledIn(*contestOpt, auth.user.userId)) {
            return ServiceResult::failure(
                protocol::StatusCode::Forbidden,
                "You are not enrolled in this contest");
        }

        const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
        if (nowUtc < contestOpt->startTime) {
            return ServiceResult::failure(
                protocol::StatusCode::Forbidden,
                "Contest has not started yet");
        }
    }

    auto problemOpt = problemRepo_.findById(problemId);
    if (!problemOpt.has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Problem not found");
    }

    // Security invariant: sort test cases by order and strip ALL hidden test cases for STUDENT.
    std::sort(
        problemOpt->testCases.begin(),
        problemOpt->testCases.end(),
        [](const models::TestCase& a, const models::TestCase& b) {
            if (a.order != b.order) {
                return a.order < b.order;
            }
            return a.testCaseId < b.testCaseId;
        });

    const bool includeHiddenTests = !isStudent;
    return ServiceResult::ok(
        "Problem retrieved",
        nlohmann::json{{"problem", problemOpt->toJson(includeHiddenTests)}});
}

ServiceResult ProblemService::addTestCase(
    const AuthContext& auth,
    const std::string& rawProblemId,
    const std::string& inputData,
    const std::string& expectedOutput,
    bool isHidden) const {
    const std::string problemId = trim(rawProblemId);
    if (problemId.empty()) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, "problemId is required");
    }
    if (inputData.size() > kMaxTestDataBytes || expectedOutput.size() > kMaxTestDataBytes) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Test case inputData and expectedOutput must each be at most 1 MiB");
    }
    if (expectedOutput.empty()) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "expectedOutput is required");
    }

    auto problemOpt = problemRepo_.findById(problemId);
    if (!problemOpt.has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Problem not found");
    }
    if (!canModifyProblem(auth, *problemOpt)) {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Only the problem owner or ADMIN may add test cases");
    }

    int maxOrder = 0;
    for (const auto& existingTc : problemOpt->testCases) {
        if (existingTc.order > maxOrder) {
            maxOrder = existingTc.order;
        }
    }

    models::TestCase tc;
    tc.testCaseId = IdGenerator::generate("TC");
    tc.inputData = inputData;
    tc.expectedOutput = expectedOutput;
    tc.isHidden = isHidden;
    tc.order = maxOrder + 1;

    std::string dbErr;
    bool notFound = false;
    if (!problemRepo_.addTestCase(problemId, tc, TimeUtils::nowUtcEpoch(), dbErr, notFound)) {
        return ServiceResult::failure(
            notFound ? protocol::StatusCode::NotFound : protocol::StatusCode::InternalError,
            dbErr);
    }

    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "TESTCASE_ADDED",
        "Added " + std::string(isHidden ? "hidden" : "public") +
            " test case " + tc.testCaseId + " to problem " + problemId);

    return ServiceResult::created(
        "Test case added successfully",
        nlohmann::json{{"testCase", tc.toJson()}});
}

ServiceResult ProblemService::listTestCases(
    const AuthContext& /*auth*/,
    const std::string& rawProblemId) const {
    const std::string problemId = trim(rawProblemId);
    if (problemId.empty()) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, "problemId is required");
    }

    auto casesOpt = problemRepo_.listTestCases(problemId);
    if (!casesOpt.has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Problem not found");
    }

    nlohmann::json arr = nlohmann::json::array();
    for (const auto& tc : *casesOpt) {
        arr.push_back(tc.toJson());
    }

    return ServiceResult::ok(
        "Test cases retrieved",
        nlohmann::json{
            {"problemId", problemId},
            {"testCases", std::move(arr)}
        });
}

ServiceResult ProblemService::deleteTestCase(
    const AuthContext& auth,
    const std::string& rawProblemId,
    const std::string& rawTestCaseId) const {
    const std::string problemId = trim(rawProblemId);
    const std::string testCaseId = trim(rawTestCaseId);
    if (problemId.empty() || testCaseId.empty()) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "problemId and testCaseId are required");
    }

    auto problemOpt = problemRepo_.findById(problemId);
    if (!problemOpt.has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Problem not found");
    }
    if (!canModifyProblem(auth, *problemOpt)) {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Only the problem owner or ADMIN may delete test cases");
    }

    std::string dbErr;
    bool problemNotFound = false;
    bool testCaseNotFound = false;
    if (!problemRepo_.deleteTestCase(
            problemId, testCaseId, TimeUtils::nowUtcEpoch(),
            dbErr, problemNotFound, testCaseNotFound)) {
        return ServiceResult::failure(
            (problemNotFound || testCaseNotFound)
                ? protocol::StatusCode::NotFound
                : protocol::StatusCode::InternalError,
            dbErr);
    }

    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "TESTCASE_DELETED",
        "Deleted test case " + testCaseId + " from problem " + problemId);

    return ServiceResult::ok(
        "Test case deleted successfully",
        nlohmann::json{{"deleted", true}});
}

} // namespace codearena::server
