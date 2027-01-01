#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace codearena::protocol {

constexpr std::size_t kMaxFrameBytes = 4U * 1024U * 1024U; // 4 MiB

// Frozen status codes matching docs/PROTOCOL.md
enum class StatusCode : int {
    Ok = 200,
    Created = 201,
    BadRequest = 400,
    Unauthorized = 401,
    Forbidden = 403,
    NotFound = 404,
    Conflict = 409,
    Unprocessable = 422,
    InternalError = 500,
    ServiceUnavailable = 503
};

// Frozen action names matching docs/PROTOCOL.md
namespace Action {
    // Module 0: System
    inline constexpr const char* kPing = "PING";

    // Module 1: Auth & User Management
    inline constexpr const char* kAuthRegisterStudent = "AUTH_REGISTER_STUDENT";
    inline constexpr const char* kAuthRegisterTeacher = "AUTH_REGISTER_TEACHER";
    inline constexpr const char* kAuthLogin = "AUTH_LOGIN";
    inline constexpr const char* kAuthLogout = "AUTH_LOGOUT";
    inline constexpr const char* kAuthValidateSession = "AUTH_VALIDATE_SESSION";

    inline constexpr const char* kUserGetProfile = "USER_GET_PROFILE";
    inline constexpr const char* kUserUpdateProfile = "USER_UPDATE_PROFILE";
    inline constexpr const char* kUserChangePassword = "USER_CHANGE_PASSWORD";
    inline constexpr const char* kUserList = "USER_LIST";
    inline constexpr const char* kUserCreate = "USER_CREATE";
    inline constexpr const char* kUserSetStatus = "USER_SET_STATUS";
    inline constexpr const char* kUserResetPassword = "USER_RESET_PASSWORD";

    // Module 2: Problem & Contest Management
    inline constexpr const char* kProblemCreate = "PROBLEM_CREATE";
    inline constexpr const char* kProblemUpdate = "PROBLEM_UPDATE";
    inline constexpr const char* kProblemDelete = "PROBLEM_DELETE";
    inline constexpr const char* kProblemList = "PROBLEM_LIST";
    inline constexpr const char* kProblemGet = "PROBLEM_GET";
    inline constexpr const char* kTestCaseAdd = "TESTCASE_ADD";
    inline constexpr const char* kTestCaseList = "TESTCASE_LIST";
    inline constexpr const char* kTestCaseDelete = "TESTCASE_DELETE";

    inline constexpr const char* kContestCreate = "CONTEST_CREATE";
    inline constexpr const char* kContestUpdate = "CONTEST_UPDATE";
    inline constexpr const char* kContestDelete = "CONTEST_DELETE";
    inline constexpr const char* kContestAddProblem = "CONTEST_ADD_PROBLEM";
    inline constexpr const char* kContestRemoveProblem = "CONTEST_REMOVE_PROBLEM";
    inline constexpr const char* kContestUpdateStatus = "CONTEST_UPDATE_STATUS";
    inline constexpr const char* kContestList = "CONTEST_LIST";
    inline constexpr const char* kContestGet = "CONTEST_GET";
    inline constexpr const char* kContestJoin = "CONTEST_JOIN";
    inline constexpr const char* kContestGetProblems = "CONTEST_GET_PROBLEMS";

    // Module 3: Editor & Drafts
    inline constexpr const char* kDraftSave = "DRAFT_SAVE";
    inline constexpr const char* kDraftLoad = "DRAFT_LOAD";
    inline constexpr const char* kContestHeartbeat = "CONTEST_HEARTBEAT";
    inline constexpr const char* kActivityLogEvent = "ACTIVITY_LOG_EVENT";

    // Module 4 & 5: Submissions & Judging
    inline constexpr const char* kSubmissionCreate = "SUBMISSION_CREATE";
    inline constexpr const char* kSubmissionGet = "SUBMISSION_GET";
    inline constexpr const char* kSubmissionListMine = "SUBMISSION_LIST_MINE";
    inline constexpr const char* kSubmissionListContest = "SUBMISSION_LIST_CONTEST";

    // Module 6: Monitoring
    inline constexpr const char* kMonitorContestSummary = "MONITOR_CONTEST_SUMMARY";
    inline constexpr const char* kMonitorActiveParticipants = "MONITOR_ACTIVE_PARTICIPANTS";
    inline constexpr const char* kMonitorActivityLogs = "MONITOR_ACTIVITY_LOGS";

    // Module 7: Stretch Goals
    inline constexpr const char* kLeaderboardGet = "LEADERBOARD_GET";
    inline constexpr const char* kSimilarityRunCheck = "SIMILARITY_RUN_CHECK";
    inline constexpr const char* kSimilarityGetReport = "SIMILARITY_GET_REPORT";
} // namespace Action

} // namespace codearena::protocol
