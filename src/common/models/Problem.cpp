#include "common/models/Problem.hpp"

#include <utility>

namespace codearena::models {

std::string difficultyToString(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy:
            return "EASY";
        case Difficulty::Medium:
            return "MEDIUM";
        case Difficulty::Hard:
            return "HARD";
    }
    return "EASY";
}

std::optional<Difficulty> difficultyFromString(const std::string& value) {
    if (value == "EASY") {
        return Difficulty::Easy;
    }
    if (value == "MEDIUM") {
        return Difficulty::Medium;
    }
    if (value == "HARD") {
        return Difficulty::Hard;
    }
    return std::nullopt;
}

nlohmann::json TestCase::toJson() const {
    return nlohmann::json{
        {"testCaseId", testCaseId},
        {"inputData", inputData},
        {"expectedOutput", expectedOutput},
        {"isHidden", isHidden},
        {"order", order}
    };
}

TestCase TestCase::fromJson(const nlohmann::json& j) {
    TestCase tc;
    tc.testCaseId = j.value("testCaseId", "");
    tc.inputData = j.value("inputData", "");
    tc.expectedOutput = j.value("expectedOutput", "");
    tc.isHidden = j.value("isHidden", false);
    tc.order = j.value("order", 0);
    return tc;
}

nlohmann::json Problem::toJson(bool includeHiddenTests) const {
    nlohmann::json serializedCases = nlohmann::json::array();
    int computedPublicCount = 0;
    int computedHiddenCount = 0;

    for (const auto& tc : testCases) {
        if (tc.isHidden) {
            ++computedHiddenCount;
            if (!includeHiddenTests) {
                continue;
            }
        } else {
            ++computedPublicCount;
        }
        serializedCases.push_back(tc.toJson());
    }

    const int effectivePublicCount = testCases.empty() ? publicTestCount : computedPublicCount;
    const int effectiveHiddenCount = testCases.empty() ? hiddenTestCount : computedHiddenCount;

    nlohmann::json result{
        {"problemId", problemId},
        {"title", title},
        {"statement", statement},
        {"inputFormat", inputFormat},
        {"outputFormat", outputFormat},
        {"constraints", constraints},
        {"difficulty", difficultyToString(difficulty)},
        {"tags", tags},
        {"timeLimitMs", timeLimitMs},
        {"memoryLimitKb", memoryLimitKb},
        {"createdBy", createdBy},
        {"testCases", std::move(serializedCases)},
        {"publicTestCount", effectivePublicCount},
        {"createdAt", createdAt},
        {"updatedAt", updatedAt}
    };

    if (includeHiddenTests) {
        result["hiddenTestCount"] = effectiveHiddenCount;
    }

    return result;
}

Problem Problem::fromJson(const nlohmann::json& j) {
    Problem problem;
    problem.problemId = j.value("problemId", "");
    problem.title = j.value("title", "");
    problem.statement = j.value("statement", "");
    problem.inputFormat = j.value("inputFormat", "");
    problem.outputFormat = j.value("outputFormat", "");
    problem.constraints = j.value("constraints", "");
    if (j.contains("difficulty") && j["difficulty"].is_string()) {
        problem.difficulty =
            difficultyFromString(j["difficulty"].get<std::string>()).value_or(Difficulty::Easy);
    }
    if (j.contains("tags") && j["tags"].is_array()) {
        for (const auto& item : j["tags"]) {
            if (item.is_string()) {
                problem.tags.push_back(item.get<std::string>());
            }
        }
    }
    problem.timeLimitMs = j.value("timeLimitMs", 1000);
    problem.memoryLimitKb = j.value("memoryLimitKb", 262144);
    problem.createdBy = j.value("createdBy", "");

    int countedPublic = 0;
    int countedHidden = 0;
    if (j.contains("testCases") && j["testCases"].is_array()) {
        for (const auto& item : j["testCases"]) {
            if (item.is_object()) {
                TestCase tc = TestCase::fromJson(item);
                if (tc.isHidden) {
                    ++countedHidden;
                } else {
                    ++countedPublic;
                }
                problem.testCases.push_back(std::move(tc));
            }
        }
    }

    problem.publicTestCount = j.contains("publicTestCount")
                                  ? j.value("publicTestCount", countedPublic)
                                  : countedPublic;
    problem.hiddenTestCount = j.contains("hiddenTestCount")
                                  ? j.value("hiddenTestCount", countedHidden)
                                  : countedHidden;
    problem.createdAt = j.value("createdAt", std::int64_t{0});
    problem.updatedAt = j.value("updatedAt", std::int64_t{0});
    return problem;
}

} // namespace codearena::models
