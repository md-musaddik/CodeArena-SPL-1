#include "common/models/Contest.hpp"
#include "common/models/Problem.hpp"
#include "common/models/User.hpp"

#include <cstdint>
#include <gtest/gtest.h>
#include <string>

using namespace codearena::models;

TEST(ModelTest, UserEnumConversions) {
    EXPECT_EQ(userRoleToString(UserRole::Student), "STUDENT");
    EXPECT_EQ(userRoleToString(UserRole::Instructor), "INSTRUCTOR");
    EXPECT_EQ(userRoleToString(UserRole::Admin), "ADMIN");

    EXPECT_EQ(userRoleFromString("STUDENT"), UserRole::Student);
    EXPECT_EQ(userRoleFromString("INSTRUCTOR"), UserRole::Instructor);
    EXPECT_EQ(userRoleFromString("ADMIN"), UserRole::Admin);
    EXPECT_FALSE(userRoleFromString("UNKNOWN").has_value());
    EXPECT_FALSE(userRoleFromString("student").has_value());

    EXPECT_EQ(userStatusToString(UserStatus::Active), "ACTIVE");
    EXPECT_EQ(userStatusToString(UserStatus::Suspended), "SUSPENDED");

    EXPECT_EQ(userStatusFromString("ACTIVE"), UserStatus::Active);
    EXPECT_EQ(userStatusFromString("SUSPENDED"), UserStatus::Suspended);
    EXPECT_FALSE(userStatusFromString("BANNED").has_value());
}

TEST(ModelTest, UserJsonRoundTripNeverIncludesPasswords) {
    User original;
    original.userId = "USR-0002";
    original.username = "prof_atiqur";
    original.fullName = "Md Atiqur Rahman";
    original.role = UserRole::Instructor;
    original.studentId = "";
    original.department = "SWE";
    original.status = UserStatus::Active;
    original.enrolledContests = {};
    original.managedContests = {"C101", "C102"};
    original.createdAt = 1735710000;
    original.updatedAt = 1735710500;

    const nlohmann::json compact = original.toJson(false);
    EXPECT_FALSE(compact.contains("enrolledContests"));
    EXPECT_FALSE(compact.contains("managedContests"));
    EXPECT_FALSE(compact.contains("password"));
    EXPECT_FALSE(compact.contains("passwordHash"));
    EXPECT_FALSE(compact.contains("passwordSalt"));
    EXPECT_EQ(compact["role"], "INSTRUCTOR");
    EXPECT_EQ(compact["status"], "ACTIVE");

    const nlohmann::json full = original.toJson(true);
    EXPECT_TRUE(full.contains("enrolledContests"));
    EXPECT_TRUE(full.contains("managedContests"));
    EXPECT_FALSE(full.contains("password"));
    EXPECT_FALSE(full.contains("passwordHash"));
    EXPECT_FALSE(full.contains("passwordSalt"));
    ASSERT_EQ(full["managedContests"].size(), 2U);

    nlohmann::json withSecrets = full;
    withSecrets["passwordHash"] = "secret-hash";
    withSecrets["passwordSalt"] = "secret-salt";

    const User parsed = User::fromJson(withSecrets);
    EXPECT_EQ(parsed.userId, original.userId);
    EXPECT_EQ(parsed.username, original.username);
    EXPECT_EQ(parsed.fullName, original.fullName);
    EXPECT_EQ(parsed.role, UserRole::Instructor);
    EXPECT_EQ(parsed.department, "SWE");
    EXPECT_EQ(parsed.status, UserStatus::Active);
    EXPECT_EQ(parsed.managedContests, original.managedContests);
    EXPECT_EQ(parsed.createdAt, original.createdAt);
    EXPECT_EQ(parsed.updatedAt, original.updatedAt);

    const nlohmann::json reserialized = parsed.toJson(true);
    EXPECT_FALSE(reserialized.contains("passwordHash"));
    EXPECT_FALSE(reserialized.contains("passwordSalt"));
}

TEST(ModelTest, ProblemDifficultyAndHiddenTestStripping) {
    EXPECT_EQ(difficultyToString(Difficulty::Easy), "EASY");
    EXPECT_EQ(difficultyToString(Difficulty::Medium), "MEDIUM");
    EXPECT_EQ(difficultyToString(Difficulty::Hard), "HARD");
    EXPECT_EQ(difficultyFromString("EASY"), Difficulty::Easy);
    EXPECT_EQ(difficultyFromString("MEDIUM"), Difficulty::Medium);
    EXPECT_EQ(difficultyFromString("HARD"), Difficulty::Hard);
    EXPECT_FALSE(difficultyFromString("EXTREME").has_value());

    Problem problem;
    problem.problemId = "P101";
    problem.title = "Two Sum";
    problem.statement = "Given a and b, print a + b.";
    problem.inputFormat = "Two integers a and b.";
    problem.outputFormat = "Single integer.";
    problem.constraints = "-10^9 <= a, b <= 10^9";
    problem.difficulty = Difficulty::Medium;
    problem.tags = {"math", "basics"};
    problem.timeLimitMs = 1500;
    problem.memoryLimitKb = 131072;
    problem.createdBy = "USR-0002";
    problem.createdAt = 1735710000;
    problem.updatedAt = 1735710050;
    problem.testCases = {
        {"TC-001", "2 3\n", "5\n", false, 1},
        {"TC-002", "1000000000 1000000000\n", "2000000000\n", true, 2},
        {"TC-003", "-4 7\n", "3\n", false, 3},
        {"TC-004", "-1000000000 -1000000000\n", "-2000000000\n", true, 4}
    };

    const nlohmann::json teacherJson = problem.toJson(true);
    ASSERT_EQ(teacherJson["testCases"].size(), 4U);
    EXPECT_EQ(teacherJson["publicTestCount"], 2);
    EXPECT_EQ(teacherJson["hiddenTestCount"], 2);
    EXPECT_EQ(teacherJson["difficulty"], "MEDIUM");
    EXPECT_EQ(teacherJson["timeLimitMs"], 1500);
    EXPECT_EQ(teacherJson["memoryLimitKb"], 131072);

    const nlohmann::json studentJson = problem.toJson(false);
    ASSERT_EQ(studentJson["testCases"].size(), 2U);
    EXPECT_EQ(studentJson["publicTestCount"], 2);
    EXPECT_FALSE(studentJson.contains("hiddenTestCount"));
    for (const auto& tc : studentJson["testCases"]) {
        EXPECT_FALSE(tc.value("isHidden", true));
    }
    EXPECT_EQ(studentJson["testCases"][0]["testCaseId"], "TC-001");
    EXPECT_EQ(studentJson["testCases"][1]["testCaseId"], "TC-003");

    const Problem parsed = Problem::fromJson(teacherJson);
    EXPECT_EQ(parsed.problemId, "P101");
    EXPECT_EQ(parsed.difficulty, Difficulty::Medium);
    EXPECT_EQ(parsed.tags, problem.tags);
    ASSERT_EQ(parsed.testCases.size(), 4U);
    EXPECT_TRUE(parsed.testCases[1].isHidden);
    EXPECT_EQ(parsed.testCases[1].expectedOutput, "2000000000\n");
    EXPECT_EQ(parsed.publicTestCount, 2);
    EXPECT_EQ(parsed.hiddenTestCount, 2);

    // Summary object without testCases retains stored counts.
    Problem summary;
    summary.problemId = "P102";
    summary.publicTestCount = 1;
    summary.hiddenTestCount = 3;
    const nlohmann::json summaryJson = summary.toJson(true);
    EXPECT_EQ(summaryJson["publicTestCount"], 1);
    EXPECT_EQ(summaryJson["hiddenTestCount"], 3);
}

TEST(ModelTest, ContestPhaseBoundariesRemainingSecondsAndRosterVisibility) {
    EXPECT_EQ(contestStatusToString(ContestStatus::Draft), "DRAFT");
    EXPECT_EQ(contestStatusToString(ContestStatus::Published), "PUBLISHED");
    EXPECT_EQ(contestStatusToString(ContestStatus::Ended), "ENDED");
    EXPECT_EQ(contestStatusFromString("PUBLISHED"), ContestStatus::Published);
    EXPECT_FALSE(contestStatusFromString("ARCHIVED").has_value());

    EXPECT_EQ(contestPhaseToString(ContestPhase::Draft), "DRAFT");
    EXPECT_EQ(contestPhaseToString(ContestPhase::Upcoming), "UPCOMING");
    EXPECT_EQ(contestPhaseToString(ContestPhase::Running), "RUNNING");
    EXPECT_EQ(contestPhaseToString(ContestPhase::Ended), "ENDED");
    EXPECT_EQ(contestPhaseFromString("RUNNING"), ContestPhase::Running);
    EXPECT_FALSE(contestPhaseFromString("PAUSED").has_value());

    Contest contest;
    contest.contestId = "C101";
    contest.title = "SPL-1 Lab Quiz 01";
    contest.description = "Supervised C++17 Lab Assessment";
    contest.createdBy = "USR-0002";
    contest.startTime = 1736143200;
    contest.endTime = 1736146800; // 3600s duration
    contest.problemIds = {"P101", "P102"};
    contest.enrolledStudents = {
        {"USR-0001", "240042102", "musaddik_s", 1736143210}
    };
    contest.allowLateSubmission = false;
    contest.createdAt = 1735710000;
    contest.updatedAt = 1735710100;

    // Draft ignores clock window.
    contest.status = ContestStatus::Draft;
    EXPECT_EQ(contest.computePhase(contest.startTime + 100), ContestPhase::Draft);
    EXPECT_EQ(contest.remainingSeconds(contest.startTime + 100), 0);

    // Published: upcoming, exact start boundary, mid-contest, exact end boundary, ended.
    contest.status = ContestStatus::Published;
    EXPECT_EQ(contest.computePhase(contest.startTime - 120), ContestPhase::Upcoming);
    EXPECT_EQ(contest.remainingSeconds(contest.startTime - 120), 120);

    EXPECT_EQ(contest.computePhase(contest.startTime), ContestPhase::Running);
    EXPECT_EQ(contest.remainingSeconds(contest.startTime), 3600);

    EXPECT_EQ(contest.computePhase(contest.startTime + 600), ContestPhase::Running);
    EXPECT_EQ(contest.remainingSeconds(contest.startTime + 600), 3000);

    EXPECT_EQ(contest.computePhase(contest.endTime), ContestPhase::Running);
    EXPECT_EQ(contest.remainingSeconds(contest.endTime), 0);

    EXPECT_EQ(contest.computePhase(contest.endTime + 1), ContestPhase::Ended);
    EXPECT_EQ(contest.remainingSeconds(contest.endTime + 1), 0);

    // Manual Ended overrides clock even before endTime.
    contest.status = ContestStatus::Ended;
    EXPECT_EQ(contest.computePhase(contest.startTime + 100), ContestPhase::Ended);
    EXPECT_EQ(contest.remainingSeconds(contest.startTime + 100), 0);

    // Roster hidden vs shown.
    const nlohmann::json studentView = contest.toJson(false);
    EXPECT_FALSE(studentView.contains("enrolledStudents"));
    EXPECT_EQ(studentView["contestId"], "C101");
    EXPECT_EQ(studentView["status"], "ENDED");

    const nlohmann::json teacherView = contest.toJson(true);
    ASSERT_TRUE(teacherView.contains("enrolledStudents"));
    ASSERT_EQ(teacherView["enrolledStudents"].size(), 1U);
    EXPECT_EQ(teacherView["enrolledStudents"][0]["studentId"], "240042102");

    const Contest parsed = Contest::fromJson(teacherView);
    EXPECT_EQ(parsed.contestId, "C101");
    EXPECT_EQ(parsed.status, ContestStatus::Ended);
    EXPECT_EQ(parsed.problemIds, contest.problemIds);
    ASSERT_EQ(parsed.enrolledStudents.size(), 1U);
    EXPECT_EQ(parsed.enrolledStudents[0].username, "musaddik_s");
    EXPECT_EQ(parsed.enrolledStudents[0].joinedAt, std::int64_t{1736143210});
}
