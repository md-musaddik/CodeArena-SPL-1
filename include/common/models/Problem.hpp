#pragma once

#include <cstdint>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

namespace codearena::models {

enum class Difficulty {
    Easy,
    Medium,
    Hard
};

std::string difficultyToString(Difficulty difficulty);
std::optional<Difficulty> difficultyFromString(const std::string& value);

struct TestCase {
    std::string testCaseId;
    std::string inputData;
    std::string expectedOutput;
    bool isHidden = false;
    int order = 0;

    nlohmann::json toJson() const;
    static TestCase fromJson(const nlohmann::json& j);
};

struct Problem {
    std::string problemId;
    std::string title;
    std::string statement;
    std::string inputFormat;
    std::string outputFormat;
    std::string constraints;
    Difficulty difficulty = Difficulty::Easy;
    std::vector<std::string> tags;
    int timeLimitMs = 1000;
    int memoryLimitKb = 262144;
    std::string createdBy;
    std::vector<TestCase> testCases;
    int publicTestCount = 0;
    int hiddenTestCount = 0;
    std::int64_t createdAt = 0;
    std::int64_t updatedAt = 0;

    // Security invariant: when includeHiddenTests is false, every TestCase with
    // isHidden == true is filtered out and hiddenTestCount is omitted.
    nlohmann::json toJson(bool includeHiddenTests) const;
    static Problem fromJson(const nlohmann::json& j);
};

} // namespace codearena::models
