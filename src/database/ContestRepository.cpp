#include "database/ContestRepository.hpp"

#include "common/Logger.hpp"

#include <bsoncxx/builder/basic/array.hpp>
#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <bsoncxx/document/view.hpp>
#include <bsoncxx/types.hpp>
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

bsoncxx::document::value enrolledStudentToBson(const models::EnrolledStudent& s) {
    return make_document(
        kvp("userId", s.userId),
        kvp("studentId", s.studentId),
        kvp("username", s.username),
        kvp("joinedAt", s.joinedAt));
}

models::EnrolledStudent enrolledStudentFromBson(const bsoncxx::document::view& doc) {
    models::EnrolledStudent s;
    s.userId = getStr(doc, "userId");
    s.studentId = getStr(doc, "studentId");
    s.username = getStr(doc, "username");
    s.joinedAt = getInt64(doc, "joinedAt");
    return s;
}

models::Contest contestFromBson(const bsoncxx::document::view& doc) {
    models::Contest c;
    c.contestId = getStr(doc, "contestId");
    c.title = getStr(doc, "title");
    c.description = getStr(doc, "description");
    c.createdBy = getStr(doc, "createdBy");
    c.startTime = getInt64(doc, "startTime");
    c.endTime = getInt64(doc, "endTime");
    c.status = models::contestStatusFromString(getStr(doc, "status", "DRAFT"))
                   .value_or(models::ContestStatus::Draft);
    c.problemIds = getStringArray(doc, "problemIds");

    auto enrolledElem = doc["enrolledStudents"];
    if (enrolledElem && enrolledElem.type() == bsoncxx::type::k_array) {
        for (const auto& item : enrolledElem.get_array().value) {
            if (item.type() == bsoncxx::type::k_document) {
                c.enrolledStudents.push_back(enrolledStudentFromBson(item.get_document().value));
            }
        }
    }

    c.allowLateSubmission = getBool(doc, "allowLateSubmission", false);
    c.createdAt = getInt64(doc, "createdAt");
    c.updatedAt = getInt64(doc, "updatedAt");
    return c;
}

bsoncxx::array::value stringVectorToBsonArray(const std::vector<std::string>& items) {
    bsoncxx::builder::basic::array arr;
    for (const auto& item : items) {
        arr.append(item);
    }
    return arr.extract();
}

} // namespace

ContestRepository::ContestRepository(const DatabaseManager& dbManager)
    : dbManager_(dbManager) {}

bool ContestRepository::insert(
    const models::Contest& contest,
    std::string& errorOut,
    bool& isDuplicateOut) const {
    isDuplicateOut = false;
    try {
        auto client = dbManager_.acquireClient();
        auto db = (*client)[dbManager_.dbName()];
        auto contestsCol = db["contests"];

        bsoncxx::builder::basic::array enrolledArr;
        for (const auto& student : contest.enrolledStudents) {
            enrolledArr.append(enrolledStudentToBson(student));
        }

        const auto doc = make_document(
            kvp("contestId", contest.contestId),
            kvp("title", contest.title),
            kvp("description", contest.description),
            kvp("createdBy", contest.createdBy),
            kvp("startTime", contest.startTime),
            kvp("endTime", contest.endTime),
            kvp("status", models::contestStatusToString(contest.status)),
            kvp("problemIds", stringVectorToBsonArray(contest.problemIds)),
            kvp("enrolledStudents", enrolledArr.extract()),
            kvp("allowLateSubmission", contest.allowLateSubmission),
            kvp("createdAt", contest.createdAt),
            kvp("updatedAt", contest.updatedAt));

        contestsCol.insert_one(doc.view());

        if (!contest.createdBy.empty()) {
            try {
                auto usersCol = db["users"];
                usersCol.update_one(
                    make_document(kvp("userId", contest.createdBy)),
                    make_document(
                        kvp("$addToSet", make_document(kvp("managedContests", contest.contestId))),
                        kvp("$set", make_document(kvp("updatedAt", contest.updatedAt)))));
            } catch (const std::exception& ex) {
                Logger::warn(
                    "ContestRepository::insert: failed to update creator managedContests: " +
                    std::string(ex.what()));
            }
        }

        return true;
    } catch (const mongocxx::bulk_write_exception& ex) {
        const std::string msg = ex.what();
        if (msg.find("E11000") != std::string::npos || msg.find("duplicate key") != std::string::npos) {
            isDuplicateOut = true;
            errorOut = "Duplicate contestId";
        } else {
            errorOut = "Database write error: " + msg;
        }
        return false;
    } catch (const std::exception& ex) {
        const std::string msg = ex.what();
        if (msg.find("E11000") != std::string::npos || msg.find("duplicate key") != std::string::npos) {
            isDuplicateOut = true;
            errorOut = "Duplicate contestId";
        } else {
            errorOut = "Failed to insert contest: " + msg;
        }
        return false;
    }
}

std::optional<models::Contest> ContestRepository::findById(const std::string& contestId) const {
    if (contestId.empty()) {
        return std::nullopt;
    }
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["contests"];
        auto result = col.find_one(make_document(kvp("contestId", contestId)));
        if (result) {
            return contestFromBson(result->view());
        }
    } catch (const std::exception& ex) {
        Logger::error(std::string("ContestRepository::findById failed: ") + ex.what());
    }
    return std::nullopt;
}

std::vector<models::Contest> ContestRepository::listAll() const {
    std::vector<models::Contest> contests;
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["contests"];

        mongocxx::options::find opts;
        opts.sort(make_document(kvp("startTime", -1)));

        auto cursor = col.find(make_document().view(), opts);
        for (const auto& doc : cursor) {
            contests.push_back(contestFromBson(doc));
        }
    } catch (const std::exception& ex) {
        Logger::error(std::string("ContestRepository::listAll failed: ") + ex.what());
    }
    return contests;
}

bool ContestRepository::update(
    const models::Contest& contest,
    std::string& errorOut,
    bool& notFoundOut) const {
    notFoundOut = false;
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["contests"];

        auto res = col.update_one(
            make_document(kvp("contestId", contest.contestId)),
            make_document(kvp(
                "$set",
                make_document(
                    kvp("title", contest.title),
                    kvp("description", contest.description),
                    kvp("startTime", contest.startTime),
                    kvp("endTime", contest.endTime),
                    kvp("allowLateSubmission", contest.allowLateSubmission),
                    kvp("updatedAt", contest.updatedAt)))));

        if (!res || res->matched_count() == 0) {
            notFoundOut = true;
            errorOut = "Contest not found";
            return false;
        }
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to update contest: ") + ex.what();
        return false;
    }
}

bool ContestRepository::remove(
    const std::string& contestId,
    std::string& errorOut,
    bool& notFoundOut) const {
    notFoundOut = false;
    try {
        auto client = dbManager_.acquireClient();
        auto db = (*client)[dbManager_.dbName()];
        auto contestsCol = db["contests"];

        auto res = contestsCol.delete_one(make_document(kvp("contestId", contestId)));
        if (!res || res->deleted_count() == 0) {
            notFoundOut = true;
            errorOut = "Contest not found";
            return false;
        }

        try {
            auto usersCol = db["users"];
            usersCol.update_many(
                make_document(
                    kvp("$or", bsoncxx::builder::basic::make_array(
                                   make_document(kvp("managedContests", contestId)),
                                   make_document(kvp("enrolledContests", contestId))))),
                make_document(kvp(
                    "$pull",
                    make_document(
                        kvp("managedContests", contestId),
                        kvp("enrolledContests", contestId)))));
        } catch (const std::exception& ex) {
            Logger::warn(
                "ContestRepository::remove: failed to clean up user contest references: " +
                std::string(ex.what()));
        }

        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to delete contest: ") + ex.what();
        return false;
    }
}

bool ContestRepository::addProblem(
    const std::string& contestId,
    const std::string& problemId,
    std::int64_t updatedAt,
    std::string& errorOut,
    bool& notFoundOut) const {
    notFoundOut = false;
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["contests"];

        auto res = col.update_one(
            make_document(kvp("contestId", contestId)),
            make_document(
                kvp("$addToSet", make_document(kvp("problemIds", problemId))),
                kvp("$set", make_document(kvp("updatedAt", updatedAt)))));

        if (!res || res->matched_count() == 0) {
            notFoundOut = true;
            errorOut = "Contest not found";
            return false;
        }
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to attach problem to contest: ") + ex.what();
        return false;
    }
}

bool ContestRepository::removeProblem(
    const std::string& contestId,
    const std::string& problemId,
    std::int64_t updatedAt,
    std::string& errorOut,
    bool& notFoundOut) const {
    notFoundOut = false;
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["contests"];

        auto res = col.update_one(
            make_document(kvp("contestId", contestId)),
            make_document(
                kvp("$pull", make_document(kvp("problemIds", problemId))),
                kvp("$set", make_document(kvp("updatedAt", updatedAt)))));

        if (!res || res->matched_count() == 0) {
            notFoundOut = true;
            errorOut = "Contest not found";
            return false;
        }
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to remove problem from contest: ") + ex.what();
        return false;
    }
}

bool ContestRepository::updateStatus(
    const std::string& contestId,
    models::ContestStatus status,
    std::int64_t updatedAt,
    std::string& errorOut,
    bool& notFoundOut) const {
    notFoundOut = false;
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["contests"];

        auto res = col.update_one(
            make_document(kvp("contestId", contestId)),
            make_document(kvp(
                "$set",
                make_document(
                    kvp("status", models::contestStatusToString(status)),
                    kvp("updatedAt", updatedAt)))));

        if (!res || res->matched_count() == 0) {
            notFoundOut = true;
            errorOut = "Contest not found";
            return false;
        }
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to update contest status: ") + ex.what();
        return false;
    }
}

bool ContestRepository::enrollStudent(
    const std::string& contestId,
    const models::EnrolledStudent& student,
    std::int64_t updatedAt,
    std::string& errorOut,
    bool& notFoundOut,
    bool& alreadyEnrolledOut) const {
    notFoundOut = false;
    alreadyEnrolledOut = false;
    try {
        auto client = dbManager_.acquireClient();
        auto db = (*client)[dbManager_.dbName()];
        auto contestsCol = db["contests"];

        auto res = contestsCol.update_one(
            make_document(
                kvp("contestId", contestId),
                kvp("enrolledStudents.userId", make_document(kvp("$ne", student.userId)))),
            make_document(
                kvp("$push", make_document(kvp("enrolledStudents", enrolledStudentToBson(student)))),
                kvp("$set", make_document(kvp("updatedAt", updatedAt)))));

        if (!res || res->matched_count() == 0) {
            auto existing = contestsCol.find_one(make_document(kvp("contestId", contestId)));
            if (!existing) {
                notFoundOut = true;
                errorOut = "Contest not found";
                return false;
            }
            alreadyEnrolledOut = true;
        }

        try {
            auto usersCol = db["users"];
            usersCol.update_one(
                make_document(kvp("userId", student.userId)),
                make_document(
                    kvp("$addToSet", make_document(kvp("enrolledContests", contestId))),
                    kvp("$set", make_document(kvp("updatedAt", updatedAt)))));
        } catch (const std::exception& ex) {
            Logger::warn(
                "ContestRepository::enrollStudent: failed to update student enrolledContests: " +
                std::string(ex.what()));
        }

        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to enroll student in contest: ") + ex.what();
        return false;
    }
}

bool ContestRepository::isProblemInActiveContest(const std::string& problemId) const {
    if (problemId.empty()) {
        return false;
    }
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["contests"];
        const auto count = col.count_documents(
            make_document(kvp("status", "PUBLISHED"), kvp("problemIds", problemId)));
        return count > 0;
    } catch (const std::exception& ex) {
        Logger::error(std::string("ContestRepository::isProblemInActiveContest failed: ") + ex.what());
        // Fail safe: treat DB lookup error as active so we do not allow an unsafe delete.
        return true;
    }
}

bool ContestRepository::hasSubmissions(const std::string& contestId) const {
    if (contestId.empty()) {
        return false;
    }
    try {
        auto client = dbManager_.acquireClient();
        auto col = (*client)[dbManager_.dbName()]["submissions"];
        const auto count = col.count_documents(make_document(kvp("contestId", contestId)));
        return count > 0;
    } catch (const std::exception& ex) {
        Logger::error(std::string("ContestRepository::hasSubmissions failed: ") + ex.what());
        // Fail safe: prevent accidental deletion if submission check fails.
        return true;
    }
}

} // namespace codearena::db
