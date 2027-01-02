#include "server/handlers/ProblemHandler.hpp"

#include "common/ProtocolTypes.hpp"

#include <optional>
#include <string>
#include <vector>

namespace codearena::server {

namespace {

std::string getStringField(const nlohmann::json& obj, const char* key, const std::string& fallback = "") {
    if (obj.is_object() && obj.contains(key) && obj[key].is_string()) {
        return obj[key].get<std::string>();
    }
    return fallback;
}

std::optional<std::string> getOptionalStringField(const nlohmann::json& obj, const char* key) {
    if (obj.is_object() && obj.contains(key) && obj[key].is_string()) {
        return obj[key].get<std::string>();
    }
    return std::nullopt;
}

int getIntField(const nlohmann::json& obj, const char* key, int fallback) {
    if (obj.is_object() && obj.contains(key) && obj[key].is_number_integer()) {
        return obj[key].get<int>();
    }
    return fallback;
}

std::optional<int> getOptionalIntField(const nlohmann::json& obj, const char* key) {
    if (obj.is_object() && obj.contains(key) && obj[key].is_number_integer()) {
        return obj[key].get<int>();
    }
    return std::nullopt;
}

bool getBoolField(const nlohmann::json& obj, const char* key, bool fallback = false) {
    if (obj.is_object() && obj.contains(key) && obj[key].is_boolean()) {
        return obj[key].get<bool>();
    }
    return fallback;
}

std::vector<std::string> getStringVectorField(const nlohmann::json& obj, const char* key) {
    std::vector<std::string> values;
    if (obj.is_object() && obj.contains(key) && obj[key].is_array()) {
        for (const auto& item : obj[key]) {
            if (item.is_string()) {
                values.push_back(item.get<std::string>());
            }
        }
    }
    return values;
}

std::optional<std::vector<std::string>> getOptionalStringVectorField(
    const nlohmann::json& obj,
    const char* key) {
    if (obj.is_object() && obj.contains(key) && obj[key].is_array()) {
        return getStringVectorField(obj, key);
    }
    return std::nullopt;
}

} // namespace

ProblemHandler::ProblemHandler(
    const ProblemService& problemService,
    const AuthMiddleware& authMiddleware)
    : problemService_(problemService), authMiddleware_(authMiddleware) {}

void ProblemHandler::registerRoutes(RequestRouter& router) const {
    const std::vector<std::string> kStaffRoles = {"INSTRUCTOR", "ADMIN"};

    router.registerAction(
        protocol::Action::kProblemCreate,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return problemService_.createProblem(
                    auth,
                    getStringField(req.payload, "title"),
                    getStringField(req.payload, "statement"),
                    getStringField(req.payload, "inputFormat"),
                    getStringField(req.payload, "outputFormat"),
                    getStringField(req.payload, "constraints"),
                    getStringField(req.payload, "difficulty", "EASY"),
                    getStringVectorField(req.payload, "tags"),
                    getIntField(req.payload, "timeLimitMs", 1000),
                    getIntField(req.payload, "memoryLimitKb", 262144)).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kProblemUpdate,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return problemService_.updateProblem(
                    auth,
                    getStringField(req.payload, "problemId"),
                    getOptionalStringField(req.payload, "title"),
                    getOptionalStringField(req.payload, "statement"),
                    getOptionalStringField(req.payload, "inputFormat"),
                    getOptionalStringField(req.payload, "outputFormat"),
                    getOptionalStringField(req.payload, "constraints"),
                    getOptionalStringField(req.payload, "difficulty"),
                    getOptionalStringVectorField(req.payload, "tags"),
                    getOptionalIntField(req.payload, "timeLimitMs"),
                    getOptionalIntField(req.payload, "memoryLimitKb")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kProblemDelete,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return problemService_.deleteProblem(
                    auth,
                    getStringField(req.payload, "problemId")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kProblemList,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return problemService_.listProblems(
                    auth,
                    getStringField(req.payload, "difficulty", "ALL"),
                    getStringField(req.payload, "tag", "")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kProblemGet,
        authMiddleware_.protect(
            {},
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return problemService_.getProblem(
                    auth,
                    getStringField(req.payload, "problemId"),
                    getStringField(req.payload, "contestId")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kTestCaseAdd,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return problemService_.addTestCase(
                    auth,
                    getStringField(req.payload, "problemId"),
                    getStringField(req.payload, "inputData"),
                    getStringField(req.payload, "expectedOutput"),
                    getBoolField(req.payload, "isHidden", true)).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kTestCaseList,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return problemService_.listTestCases(
                    auth,
                    getStringField(req.payload, "problemId")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kTestCaseDelete,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return problemService_.deleteTestCase(
                    auth,
                    getStringField(req.payload, "problemId"),
                    getStringField(req.payload, "testCaseId")).toResponse(req.requestId);
            }));
}

} // namespace codearena::server
