#include "server/services/ContestService.hpp"

#include "common/IdGenerator.hpp"
#include "common/TimeUtils.hpp"
#include "common/models/Contest.hpp"
#include "common/models/Problem.hpp"

#include <algorithm>
#include <cctype>
#include <unordered_map>
#include <utility>

namespace codearena::server {

namespace {

constexpr std::size_t kMaxDescriptionBytes = 16U * 1024U;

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

bool canModifyContest(const AuthContext& auth, const models::Contest& contest) {
    return auth.user.role == "ADMIN" || contest.createdBy == auth.user.userId;
}

bool isUserEnrolled(const models::Contest& contest, const std::string& userId) {
    return std::any_of(
        contest.enrolledStudents.begin(),
        contest.enrolledStudents.end(),
        [&userId](const models::EnrolledStudent& s) {
            return s.userId == userId;
        });
}

bool validateContestFields(
    const std::string& title,
    const std::string& description,
    std::int64_t startTime,
    std::int64_t endTime,
    std::string& errorOut) {
    if (title.size() < 2 || title.size() > 120) {
        errorOut = "Invalid title: must be 2-120 characters";
        return false;
    }
    if (description.size() > kMaxDescriptionBytes) {
        errorOut = "description must be at most 16 KiB";
        return false;
    }
    if (startTime <= 0 || endTime <= 0) {
        errorOut = "startTime and endTime must be positive UTC epoch timestamps";
        return false;
    }
    if (endTime <= startTime) {
        errorOut = "endTime must be strictly greater than startTime";
        return false;
    }
    return true;
}

} // namespace

ContestService::ContestService(
    const db::ContestRepository& contestRepo,
    const db::ProblemRepository& problemRepo,
    const db::ActivityLogRepository& activityRepo)
    : contestRepo_(contestRepo),
      problemRepo_(problemRepo),
      activityRepo_(activityRepo) {}

ServiceResult ContestService::createContest(
    const AuthContext& auth,
    const std::string& rawTitle,
    const std::string& rawDescription,
    std::int64_t startTime,
    std::int64_t endTime,
    const std::string& rawStatus,
    bool allowLateSubmission) const {
    const std::string title = trim(rawTitle);
    const std::string description = trim(rawDescription);

    std::string valErr;
    if (!validateContestFields(title, description, startTime, endTime, valErr)) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, valErr);
    }

    const std::string statusStr = rawStatus.empty() ? "DRAFT" : toUpperAscii(trim(rawStatus));
    const auto parsedStatus = models::contestStatusFromString(statusStr);
    if (!parsedStatus.has_value()) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid status: must be DRAFT, PUBLISHED, or ENDED");
    }

    const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
    models::Contest contest;
    contest.contestId = IdGenerator::generate("C");
    contest.title = title;
    contest.description = description;
    contest.createdBy = auth.user.userId;
    contest.startTime = startTime;
    contest.endTime = endTime;
    contest.status = *parsedStatus;
    contest.allowLateSubmission = allowLateSubmission;
    contest.createdAt = nowUtc;
    contest.updatedAt = nowUtc;

    std::string dbErr;
    bool isDup = false;
    if (!contestRepo_.insert(contest, dbErr, isDup)) {
        return ServiceResult::failure(
            isDup ? protocol::StatusCode::Conflict : protocol::StatusCode::InternalError,
            dbErr);
    }

    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "CONTEST_CREATED",
        "Created contest " + contest.contestId + " (" + contest.title + ")",
        contest.contestId);

    nlohmann::json contestJson = contest.toJson(true);
    contestJson["phase"] = models::contestPhaseToString(contest.computePhase(nowUtc));
    contestJson["remainingSeconds"] = contest.remainingSeconds(nowUtc);
    contestJson["problemCount"] = static_cast<std::size_t>(0);
    contestJson["enrolledCount"] = static_cast<std::size_t>(0);
    contestJson["isEnrolled"] = false;

    return ServiceResult::created(
        "Contest created successfully",
        nlohmann::json{{"contest", std::move(contestJson)}});
}

ServiceResult ContestService::updateContest(
    const AuthContext& auth,
    const std::string& rawContestId,
    const std::optional<std::string>& rawTitle,
    const std::optional<std::string>& rawDescription,
    const std::optional<std::int64_t>& startTime,
    const std::optional<std::int64_t>& endTime,
    const std::optional<bool>& allowLateSubmission) const {
    const std::string contestId = trim(rawContestId);
    if (contestId.empty()) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, "contestId is required");
    }

    auto existingOpt = contestRepo_.findById(contestId);
    if (!existingOpt.has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Contest not found");
    }
    if (!canModifyContest(auth, *existingOpt)) {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Only the contest owner or ADMIN may update this contest");
    }

    models::Contest updated = *existingOpt;
    if (rawTitle.has_value()) {
        updated.title = trim(*rawTitle);
    }
    if (rawDescription.has_value()) {
        updated.description = trim(*rawDescription);
    }
    if (startTime.has_value()) {
        updated.startTime = *startTime;
    }
    if (endTime.has_value()) {
        updated.endTime = *endTime;
    }
    if (allowLateSubmission.has_value()) {
        updated.allowLateSubmission = *allowLateSubmission;
    }

    std::string valErr;
    if (!validateContestFields(
            updated.title, updated.description, updated.startTime, updated.endTime, valErr)) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, valErr);
    }

    const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
    updated.updatedAt = nowUtc;

    std::string dbErr;
    bool notFound = false;
    if (!contestRepo_.update(updated, dbErr, notFound)) {
        return ServiceResult::failure(
            notFound ? protocol::StatusCode::NotFound : protocol::StatusCode::InternalError,
            dbErr);
    }

    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "CONTEST_UPDATED",
        "Updated contest " + contestId,
        contestId);

    nlohmann::json contestJson = updated.toJson(true);
    contestJson["phase"] = models::contestPhaseToString(updated.computePhase(nowUtc));
    contestJson["remainingSeconds"] = updated.remainingSeconds(nowUtc);
    contestJson["problemCount"] = updated.problemIds.size();
    contestJson["enrolledCount"] = updated.enrolledStudents.size();
    contestJson["isEnrolled"] = false;

    return ServiceResult::ok(
        "Contest updated successfully",
        nlohmann::json{{"contest", std::move(contestJson)}});
}

ServiceResult ContestService::deleteContest(
    const AuthContext& auth,
    const std::string& rawContestId) const {
    const std::string contestId = trim(rawContestId);
    if (contestId.empty()) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, "contestId is required");
    }

    auto existingOpt = contestRepo_.findById(contestId);
    if (!existingOpt.has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Contest not found");
    }
    if (!canModifyContest(auth, *existingOpt)) {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Only the contest owner or ADMIN may delete this contest");
    }

    if (contestRepo_.hasSubmissions(contestId)) {
        return ServiceResult::failure(
            protocol::StatusCode::Conflict,
            "Cannot delete contest that already has submissions");
    }

    std::string dbErr;
    bool notFound = false;
    if (!contestRepo_.remove(contestId, dbErr, notFound)) {
        return ServiceResult::failure(
            notFound ? protocol::StatusCode::NotFound : protocol::StatusCode::InternalError,
            dbErr);
    }

    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "CONTEST_DELETED",
        "Deleted contest " + contestId,
        contestId);

    return ServiceResult::ok(
        "Contest deleted successfully",
        nlohmann::json{{"deleted", true}});
}

ServiceResult ContestService::addProblem(
    const AuthContext& auth,
    const std::string& rawContestId,
    const std::string& rawProblemId) const {
    const std::string contestId = trim(rawContestId);
    const std::string problemId = trim(rawProblemId);
    if (contestId.empty() || problemId.empty()) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "contestId and problemId are required");
    }

    auto contestOpt = contestRepo_.findById(contestId);
    if (!contestOpt.has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Contest not found");
    }
    if (!canModifyContest(auth, *contestOpt)) {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Only the contest owner or ADMIN may modify contest problems");
    }

    if (!problemRepo_.findById(problemId).has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Problem not found");
    }

    std::string dbErr;
    bool notFound = false;
    if (!contestRepo_.addProblem(contestId, problemId, TimeUtils::nowUtcEpoch(), dbErr, notFound)) {
        return ServiceResult::failure(
            notFound ? protocol::StatusCode::NotFound : protocol::StatusCode::InternalError,
            dbErr);
    }

    auto refreshed = contestRepo_.findById(contestId);
    const auto problemIds = refreshed.has_value() ? refreshed->problemIds : contestOpt->problemIds;

    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "CONTEST_PROBLEM_ADDED",
        "Attached problem " + problemId + " to contest " + contestId,
        contestId);

    return ServiceResult::ok(
        "Problem attached to contest",
        nlohmann::json{
            {"contestId", contestId},
            {"problemIds", problemIds}
        });
}

ServiceResult ContestService::removeProblem(
    const AuthContext& auth,
    const std::string& rawContestId,
    const std::string& rawProblemId) const {
    const std::string contestId = trim(rawContestId);
    const std::string problemId = trim(rawProblemId);
    if (contestId.empty() || problemId.empty()) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "contestId and problemId are required");
    }

    auto contestOpt = contestRepo_.findById(contestId);
    if (!contestOpt.has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Contest not found");
    }
    if (!canModifyContest(auth, *contestOpt)) {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Only the contest owner or ADMIN may modify contest problems");
    }

    std::string dbErr;
    bool notFound = false;
    if (!contestRepo_.removeProblem(contestId, problemId, TimeUtils::nowUtcEpoch(), dbErr, notFound)) {
        return ServiceResult::failure(
            notFound ? protocol::StatusCode::NotFound : protocol::StatusCode::InternalError,
            dbErr);
    }

    auto refreshed = contestRepo_.findById(contestId);
    const auto problemIds = refreshed.has_value() ? refreshed->problemIds : contestOpt->problemIds;

    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "CONTEST_PROBLEM_REMOVED",
        "Removed problem " + problemId + " from contest " + contestId,
        contestId);

    return ServiceResult::ok(
        "Problem removed from contest",
        nlohmann::json{
            {"contestId", contestId},
            {"problemIds", problemIds}
        });
}

ServiceResult ContestService::updateStatus(
    const AuthContext& auth,
    const std::string& rawContestId,
    const std::string& rawStatus) const {
    const std::string contestId = trim(rawContestId);
    if (contestId.empty()) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, "contestId is required");
    }

    const auto parsedStatus = models::contestStatusFromString(toUpperAscii(trim(rawStatus)));
    if (!parsedStatus.has_value()) {
        return ServiceResult::failure(
            protocol::StatusCode::BadRequest,
            "Invalid status: must be DRAFT, PUBLISHED, or ENDED");
    }

    auto contestOpt = contestRepo_.findById(contestId);
    if (!contestOpt.has_value()) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Contest not found");
    }
    if (!canModifyContest(auth, *contestOpt)) {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Only the contest owner or ADMIN may update contest status");
    }

    const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
    std::string dbErr;
    bool notFound = false;
    if (!contestRepo_.updateStatus(contestId, *parsedStatus, nowUtc, dbErr, notFound)) {
        return ServiceResult::failure(
            notFound ? protocol::StatusCode::NotFound : protocol::StatusCode::InternalError,
            dbErr);
    }

    contestOpt->status = *parsedStatus;
    const models::ContestPhase phase = contestOpt->computePhase(nowUtc);

    activityRepo_.logBestEffort(
        auth.user.userId,
        auth.user.username,
        "CONTEST_STATUS_UPDATED",
        "Updated status of contest " + contestId + " to " + models::contestStatusToString(*parsedStatus),
        contestId);

    return ServiceResult::ok(
        "Contest status updated",
        nlohmann::json{
            {"contestId", contestId},
            {"status", models::contestStatusToString(*parsedStatus)},
            {"phase", models::contestPhaseToString(phase)}
        });
}

ServiceResult ContestService::listContests(const AuthContext& auth) const {
    const bool isStudent = (auth.user.role == "STUDENT");
    const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
    const auto contests = contestRepo_.listAll();

    nlohmann::json arr = nlohmann::json::array();
    for (const auto& contest : contests) {
        if (isStudent && contest.status == models::ContestStatus::Draft) {
            continue;
        }
        const models::ContestPhase phase = contest.computePhase(nowUtc);
        arr.push_back(nlohmann::json{
            {"contestId", contest.contestId},
            {"title", contest.title},
            {"status", models::contestStatusToString(contest.status)},
            {"phase", models::contestPhaseToString(phase)},
            {"startTime", contest.startTime},
            {"endTime", contest.endTime},
            {"remainingSeconds", contest.remainingSeconds(nowUtc)},
            {"problemCount", contest.problemIds.size()},
            {"enrolledCount", contest.enrolledStudents.size()},
            {"isEnrolled", isUserEnrolled(contest, auth.user.userId)}
        });
    }

    return ServiceResult::ok(
        "Contests retrieved",
        nlohmann::json{
            {"serverTimeUtc", nowUtc},
            {"contests", std::move(arr)}
        });
}

ServiceResult ContestService::getContest(
    const AuthContext& auth,
    const std::string& rawContestId) const {
    const std::string contestId = trim(rawContestId);
    if (contestId.empty()) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, "contestId is required");
    }

    auto contestOpt = contestRepo_.findById(contestId);
    const bool isStudent = (auth.user.role == "STUDENT");
    if (!contestOpt.has_value() ||
        (isStudent && contestOpt->status == models::ContestStatus::Draft)) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Contest not found");
    }

    const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
    const bool includeRoster = !isStudent;
    nlohmann::json contestJson = contestOpt->toJson(includeRoster);
    contestJson["phase"] = models::contestPhaseToString(contestOpt->computePhase(nowUtc));
    contestJson["remainingSeconds"] = contestOpt->remainingSeconds(nowUtc);
    contestJson["problemCount"] = contestOpt->problemIds.size();
    contestJson["enrolledCount"] = contestOpt->enrolledStudents.size();
    contestJson["isEnrolled"] = isUserEnrolled(*contestOpt, auth.user.userId);

    return ServiceResult::ok(
        "Contest retrieved",
        nlohmann::json{
            {"serverTimeUtc", nowUtc},
            {"contest", std::move(contestJson)}
        });
}

ServiceResult ContestService::joinContest(
    const AuthContext& auth,
    const std::string& rawContestId) const {
    if (auth.user.role != "STUDENT") {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Only STUDENT accounts may join contests");
    }

    const std::string contestId = trim(rawContestId);
    if (contestId.empty()) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, "contestId is required");
    }

    auto contestOpt = contestRepo_.findById(contestId);
    if (!contestOpt.has_value() || contestOpt->status == models::ContestStatus::Draft) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Contest not found");
    }

    const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
    const models::ContestPhase phase = contestOpt->computePhase(nowUtc);
    if (phase == models::ContestPhase::Ended) {
        return ServiceResult::failure(
            protocol::StatusCode::Forbidden,
            "Cannot join a contest that has already ended");
    }

    models::EnrolledStudent enrollment;
    enrollment.userId = auth.user.userId;
    enrollment.studentId = auth.user.studentId;
    enrollment.username = auth.user.username;
    enrollment.joinedAt = nowUtc;

    std::string dbErr;
    bool notFound = false;
    bool alreadyEnrolled = false;
    if (!contestRepo_.enrollStudent(
            contestId, enrollment, nowUtc, dbErr, notFound, alreadyEnrolled)) {
        return ServiceResult::failure(
            notFound ? protocol::StatusCode::NotFound : protocol::StatusCode::InternalError,
            dbErr);
    }

    if (!alreadyEnrolled) {
        activityRepo_.logBestEffort(
            auth.user.userId,
            auth.user.username,
            "CONTEST_JOINED",
            "Student joined contest " + contestId,
            contestId);
    }

    return ServiceResult::ok(
        alreadyEnrolled ? "Already enrolled in contest" : "Joined contest successfully",
        nlohmann::json{
            {"joined", true},
            {"contestId", contestId},
            {"phase", models::contestPhaseToString(phase)},
            {"remainingSeconds", contestOpt->remainingSeconds(nowUtc)}
        });
}

ServiceResult ContestService::getContestProblems(
    const AuthContext& auth,
    const std::string& rawContestId) const {
    const std::string contestId = trim(rawContestId);
    if (contestId.empty()) {
        return ServiceResult::failure(protocol::StatusCode::BadRequest, "contestId is required");
    }

    auto contestOpt = contestRepo_.findById(contestId);
    const bool isStudent = (auth.user.role == "STUDENT");
    if (!contestOpt.has_value() ||
        (isStudent && contestOpt->status == models::ContestStatus::Draft)) {
        return ServiceResult::failure(protocol::StatusCode::NotFound, "Contest not found");
    }

    const std::int64_t nowUtc = TimeUtils::nowUtcEpoch();
    if (isStudent) {
        if (!isUserEnrolled(*contestOpt, auth.user.userId)) {
            return ServiceResult::failure(
                protocol::StatusCode::Forbidden,
                "You are not enrolled in this contest");
        }
        if (nowUtc < contestOpt->startTime) {
            return ServiceResult::failure(
                protocol::StatusCode::Forbidden,
                "Contest has not started yet");
        }
    }

    const auto fetchedProblems = problemRepo_.findByIds(contestOpt->problemIds);
    std::unordered_map<std::string, const models::Problem*> byId;
    byId.reserve(fetchedProblems.size());
    for (const auto& problem : fetchedProblems) {
        byId[problem.problemId] = &problem;
    }

    nlohmann::json arr = nlohmann::json::array();
    for (const auto& problemId : contestOpt->problemIds) {
        const auto it = byId.find(problemId);
        if (it == byId.end()) {
            continue;
        }
        const auto& p = *(it->second);
        arr.push_back(nlohmann::json{
            {"problemId", p.problemId},
            {"title", p.title},
            {"difficulty", models::difficultyToString(p.difficulty)},
            {"timeLimitMs", p.timeLimitMs},
            {"memoryLimitKb", p.memoryLimitKb}
        });
    }

    const models::ContestPhase phase = contestOpt->computePhase(nowUtc);
    return ServiceResult::ok(
        "Contest problems retrieved",
        nlohmann::json{
            {"contestId", contestId},
            {"phase", models::contestPhaseToString(phase)},
            {"remainingSeconds", contestOpt->remainingSeconds(nowUtc)},
            {"problems", std::move(arr)}
        });
}

} // namespace codearena::server
