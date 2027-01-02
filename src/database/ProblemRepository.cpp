#include "database/ProblemRepository.hpp"

#include "common/Logger.hpp"

#include <algorithm>
#include <bsoncxx/builder/basic/array.hpp>
#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <bsoncxx/document/view.hpp>
#include <bsoncxx/types.hpp>
#include <cctype>
#include <mongocxx/client.hpp>
#include <mongocxx/collection.hpp>
#include <mongocxx/database.hpp>
#include <mongocxx/exception/bulk_write_exception.hpp>
#include <mongocxx/options/find.hpp>
#include <utility>

namespace codearena::db {

using bsoncxx::builder::basic::kvp;
using bsoncxx::builder::basic::make_document;

namespace {

std::string getStr(const bsoncxx::document::view& doc, const char* field, const std::string& fallback = "") {
    auto elem = doc[field];
    if (elem && elem.type() == bsoncxx::type::k_string) {
        const auto sv = elem.get_string().value;
        return std::string(sv.data(), sv.size());
    }
    return fallback;
}

std::int64_t getInt64(const bsoncxx::document::view& doc, const char* field, std::int64_t fallback = 0) {
    auto elem = doc[field];
    if (!elem) {
        return fallback;
    }
    if (elem.type() == bsoncxx::type::k_int64) {
        return elem.get_int64().value;
    }
    if (elem.type() == bsoncxx::type::k_int32) {
        return static_cast<std::int64_t>(elem.get_int32().value);
    }
    return fallback;
}

int getInt32(const bsoncxx::document::view& doc, const char* field, int fallback = 0) {
    auto elem = doc[field];
    if (!elem) {
        return fallback;
    }
    if (elem.type() == bsoncxx::type::k_int32) {
        return elem.get_int32().value;
    }
    if (elem.type() == bsoncxx::type::k_int64) {
        return static_cast<int>(elem.get_int64().value);
    }
    return fallback;
}

bool getBool(const bsoncxx::document::view& doc, const char* field, bool fallback = false) {
    auto elem = doc[field];
    if (elem && elem.type() == bsoncxx::type::k_bool) {
        return elem.get_bool().value;
    }
    return fallback;
}

std::vector<std::string> getStringArray(const bsoncxx::document::view& doc, const char* field) {
    std::vector<std::string> result;
    auto elem = doc[field];
    if (elem && elem.type() == bsoncxx::type::k_array) {
        for (const auto& item : elem.get_array().value) {
            if (item.type() == bsoncxx::type::k_string) {
                const auto sv = item.get_string().value;
                result.emplace_back(sv.data(), sv.size());
            }
        }
    }
    return result;
}

std::string toLowerCopy(const std::string& input) {
    std::string out = input;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

bsoncxx::document::value testCaseToBson(const models::TestCase& tc) {
    return make_document(
        kvp("testCaseId", tc.testCaseId),
        kvp("inputData", tc.inputData),
        kvp("expectedOutput", tc.expectedOutput),
        kvp("isHidden", tc.isHidden),
        kvp("order", static_cast<std::int32_t>(tc.order)));
}

models::TestCase testCaseFromBson(const bsoncxx::document::view& doc) {
    models::TestCase tc;
    tc.testCaseId = getStr(doc, "testCaseId");
    tc.inputData = getStr(doc, "inputData");
    tc.expectedOutput = getStr(doc, "expectedOutput");
    tc.isHidden = getBool(doc, "isHidden", false);
    tc.order = getInt32(doc, "order", 0);
    return tc;
}

models::Problem problemFromBson(const bsoncxx::document::view& doc) {
    models::Problem p;
    p.problemId = getStr(doc, "problemId");
    p.title = getStr(doc, "title");
    p.statement = getStr(doc, "statement");
    p.inputFormat = getStr(doc, "inputFormat");
    p.outputFormat = getStr(doc, "outputFormat");
    p.constraints = getStr(doc, "constraints");
    p.difficulty = models::difficultyFromString(getStr(doc, "difficulty", "EASY"))
                       .value_or(models::Difficulty::Easy);
    p.tags = getStringArray(doc, "tags");
    p.timeLimitMs = getInt32(doc, "timeLimitMs", 1000);
    p.memoryLimitKb = getInt32(doc, "memoryLimitKb", 262144);
    p.createdBy = getStr(doc, "createdBy");

    int publicCount = 0;
    int hiddenCount = 0;
    auto tcElem = doc["testCases"];
    if (tcElem && tcElem.type() == bsoncxx::type::k_array) {
        for (const auto& item : tcElem.get_array().value) {
            if (item.type() == bsoncxx::type::k_document) {
                models::TestCase tc = testCaseFromBson(item.get_document().value);
                if (tc.isHidden) {
                    ++hiddenCount;
                } else {
                    ++publicCount;
                }
                p.testCases.push_back(std::move(tc));
            }
        }
    }

    p.publicTestCount = publicCount;
    p.hiddenTestCount = hiddenCount;
    p.createdAt = getInt64(doc, "createdAt");
    p.updatedAt = getInt64(doc, "updatedAt");
    return p;
}

bsoncxx::array::value stringVectorToBsonArray(const std::vector<std::string>& items) {
    bsoncxx::builder::basic::array arr;
    for (const auto& item : items) {
        arr.append(item);
    }
    return arr.extract();
}

} // namespace

ProblemRepository::ProblemRepository(const DatabaseManager& dbManager)
    : dbManager_(dbManager) {}

bool ProblemRepository::insert(
    const models::Problem& problem,
    std::string& errorOut,
    bool& isDuplicateOut) const {
    isDuplicateOut = false;
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["problems"];

        bsoncxx::builder::basic::array tcArr;
        for (const auto& tc : problem.testCases) {
            tcArr.append(testCaseToBson(tc));
        }

        const auto doc = make_document(
            kvp("problemId", problem.problemId),
            kvp("title", problem.title),
            kvp("statement", problem.statement),
            kvp("inputFormat", problem.inputFormat),
            kvp("outputFormat", problem.outputFormat),
            kvp("constraints", problem.constraints),
            kvp("difficulty", models::difficultyToString(problem.difficulty)),
            kvp("tags", stringVectorToBsonArray(problem.tags)),
            kvp("timeLimitMs", static_cast<std::int32_t>(problem.timeLimitMs)),
            kvp("memoryLimitKb", static_cast<std::int32_t>(problem.memoryLimitKb)),
            kvp("createdBy", problem.createdBy),
            kvp("testCases", tcArr.extract()),
            kvp("createdAt", problem.createdAt),
            kvp("updatedAt", problem.updatedAt));

        col.insert_one(doc.view());
        return true;
    } catch (const mongocxx::bulk_write_exception& ex) {
        const std::string msg = ex.what();
        if (msg.find("E11000") != std::string::npos || msg.find("duplicate key") != std::string::npos) {
            isDuplicateOut = true;
            errorOut = "Duplicate problemId";
        } else {
            errorOut = "Database write error: " + msg;
        }
        return false;
    } catch (const std::exception& ex) {
        const std::string msg = ex.what();
        if (msg.find("E11000") != std::string::npos || msg.find("duplicate key") != std::string::npos) {
            isDuplicateOut = true;
            errorOut = "Duplicate problemId";
        } else {
            errorOut = "Failed to insert problem: " + msg;
        }
        return false;
    }
}

std::optional<models::Problem> ProblemRepository::findById(const std::string& problemId) const {
    if (problemId.empty()) {
        return std::nullopt;
    }
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["problems"];
        auto result = col.find_one(make_document(kvp("problemId", problemId)));
        if (result) {
            return problemFromBson(result->view());
        }
    } catch (const std::exception& ex) {
        Logger::error(std::string("ProblemRepository::findById failed: ") + ex.what());
    }
    return std::nullopt;
}

std::vector<models::Problem> ProblemRepository::findByIds(
    const std::vector<std::string>& problemIds) const {
    std::vector<models::Problem> problems;
    if (problemIds.empty()) {
        return problems;
    }
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["problems"];

        auto cursor = col.find(
            make_document(kvp("problemId", make_document(kvp("$in", stringVectorToBsonArray(problemIds))))));
        for (const auto& doc : cursor) {
            problems.push_back(problemFromBson(doc));
        }
    } catch (const std::exception& ex) {
        Logger::error(std::string("ProblemRepository::findByIds failed: ") + ex.what());
    }
    return problems;
}

std::vector<models::Problem> ProblemRepository::listProblems(
    const std::string& difficultyFilter,
    const std::string& tagFilter) const {
    std::vector<models::Problem> problems;
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["problems"];

        bsoncxx::builder::basic::document filter;
        if (!difficultyFilter.empty() && difficultyFilter != "ALL") {
            filter.append(kvp("difficulty", difficultyFilter));
        }

        mongocxx::options::find opts;
        opts.sort(make_document(kvp("createdAt", -1)));

        const std::string lowerTag = toLowerCopy(tagFilter);
        auto cursor = col.find(filter.view(), opts);
        for (const auto& doc : cursor) {
            models::Problem problem = problemFromBson(doc);
            if (!lowerTag.empty()) {
                const bool hasTag = std::any_of(
                    problem.tags.begin(),
                    problem.tags.end(),
                    [&lowerTag](const std::string& tag) {
                        return toLowerCopy(tag) == lowerTag;
                    });
                if (!hasTag) {
                    continue;
                }
            }
            problems.push_back(std::move(problem));
        }
    } catch (const std::exception& ex) {
        Logger::error(std::string("ProblemRepository::listProblems failed: ") + ex.what());
    }
    return problems;
}

bool ProblemRepository::update(
    const models::Problem& problem,
    std::string& errorOut,
    bool& notFoundOut) const {
    notFoundOut = false;
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["problems"];

        auto res = col.update_one(
            make_document(kvp("problemId", problem.problemId)),
            make_document(kvp(
                "$set",
                make_document(
                    kvp("title", problem.title),
                    kvp("statement", problem.statement),
                    kvp("inputFormat", problem.inputFormat),
                    kvp("outputFormat", problem.outputFormat),
                    kvp("constraints", problem.constraints),
                    kvp("difficulty", models::difficultyToString(problem.difficulty)),
                    kvp("tags", stringVectorToBsonArray(problem.tags)),
                    kvp("timeLimitMs", static_cast<std::int32_t>(problem.timeLimitMs)),
                    kvp("memoryLimitKb", static_cast<std::int32_t>(problem.memoryLimitKb)),
                    kvp("updatedAt", problem.updatedAt)))));

        if (!res || res->matched_count() == 0) {
            notFoundOut = true;
            errorOut = "Problem not found";
            return false;
        }
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to update problem: ") + ex.what();
        return false;
    }
}

bool ProblemRepository::remove(
    const std::string& problemId,
    std::string& errorOut,
    bool& notFoundOut) const {
    notFoundOut = false;
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["problems"];

        auto res = col.delete_one(make_document(kvp("problemId", problemId)));
        if (!res || res->deleted_count() == 0) {
            notFoundOut = true;
            errorOut = "Problem not found";
            return false;
        }
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to delete problem: ") + ex.what();
        return false;
    }
}

bool ProblemRepository::addTestCase(
    const std::string& problemId,
    const models::TestCase& testCase,
    std::int64_t updatedAt,
    std::string& errorOut,
    bool& notFoundOut) const {
    notFoundOut = false;
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["problems"];

        auto res = col.update_one(
            make_document(kvp("problemId", problemId)),
            make_document(
                kvp("$push", make_document(kvp("testCases", testCaseToBson(testCase)))),
                kvp("$set", make_document(kvp("updatedAt", updatedAt)))));

        if (!res || res->matched_count() == 0) {
            notFoundOut = true;
            errorOut = "Problem not found";
            return false;
        }
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to add test case: ") + ex.what();
        return false;
    }
}

std::optional<std::vector<models::TestCase>> ProblemRepository::listTestCases(
    const std::string& problemId) const {
    auto problem = findById(problemId);
    if (!problem.has_value()) {
        return std::nullopt;
    }
    std::sort(
        problem->testCases.begin(),
        problem->testCases.end(),
        [](const models::TestCase& a, const models::TestCase& b) {
            if (a.order != b.order) {
                return a.order < b.order;
            }
            return a.testCaseId < b.testCaseId;
        });
    return problem->testCases;
}

bool ProblemRepository::deleteTestCase(
    const std::string& problemId,
    const std::string& testCaseId,
    std::int64_t updatedAt,
    std::string& errorOut,
    bool& problemNotFoundOut,
    bool& testCaseNotFoundOut) const {
    problemNotFoundOut = false;
    testCaseNotFoundOut = false;
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["problems"];

        auto res = col.update_one(
            make_document(kvp("problemId", problemId)),
            make_document(
                kvp("$pull", make_document(kvp("testCases", make_document(kvp("testCaseId", testCaseId))))),
                kvp("$set", make_document(kvp("updatedAt", updatedAt)))));

        if (!res || res->matched_count() == 0) {
            problemNotFoundOut = true;
            errorOut = "Problem not found";
            return false;
        }
        if (res->modified_count() == 0) {
            testCaseNotFoundOut = true;
            errorOut = "Test case not found";
            return false;
        }
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to delete test case: ") + ex.what();
        return false;
    }
}

} // namespace codearena::db
