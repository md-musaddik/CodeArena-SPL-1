#include "server/handlers/ContestHandler.hpp"

#include "common/ProtocolTypes.hpp"

#include <cstdint>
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

std::int64_t getInt64Field(const nlohmann::json& obj, const char* key, std::int64_t fallback = 0) {
    if (obj.is_object() && obj.contains(key) && obj[key].is_number_integer()) {
        return obj[key].get<std::int64_t>();
    }
    return fallback;
}

std::optional<std::int64_t> getOptionalInt64Field(const nlohmann::json& obj, const char* key) {
    if (obj.is_object() && obj.contains(key) && obj[key].is_number_integer()) {
        return obj[key].get<std::int64_t>();
    }
    return std::nullopt;
}

bool getBoolField(const nlohmann::json& obj, const char* key, bool fallback = false) {
    if (obj.is_object() && obj.contains(key) && obj[key].is_boolean()) {
        return obj[key].get<bool>();
    }
    return fallback;
}

std::optional<bool> getOptionalBoolField(const nlohmann::json& obj, const char* key) {
    if (obj.is_object() && obj.contains(key) && obj[key].is_boolean()) {
        return obj[key].get<bool>();
    }
    return std::nullopt;
}

} // namespace

ContestHandler::ContestHandler(
    const ContestService& contestService,
    const AuthMiddleware& authMiddleware)
    : contestService_(contestService), authMiddleware_(authMiddleware) {}

void ContestHandler::registerRoutes(RequestRouter& router) const {
    const std::vector<std::string> kStaffRoles = {"INSTRUCTOR", "ADMIN"};
    const std::vector<std::string> kStudentOnly = {"STUDENT"};

    router.registerAction(
        protocol::Action::kContestCreate,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return contestService_.createContest(
                    auth,
                    getStringField(req.payload, "title"),
                    getStringField(req.payload, "description"),
                    getInt64Field(req.payload, "startTime", 0),
                    getInt64Field(req.payload, "endTime", 0),
                    getStringField(req.payload, "status", "DRAFT"),
                    getBoolField(req.payload, "allowLateSubmission", false)).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kContestUpdate,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return contestService_.updateContest(
                    auth,
                    getStringField(req.payload, "contestId"),
                    getOptionalStringField(req.payload, "title"),
                    getOptionalStringField(req.payload, "description"),
                    getOptionalInt64Field(req.payload, "startTime"),
                    getOptionalInt64Field(req.payload, "endTime"),
                    getOptionalBoolField(req.payload, "allowLateSubmission")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kContestDelete,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return contestService_.deleteContest(
                    auth,
                    getStringField(req.payload, "contestId")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kContestAddProblem,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return contestService_.addProblem(
                    auth,
                    getStringField(req.payload, "contestId"),
                    getStringField(req.payload, "problemId")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kContestRemoveProblem,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return contestService_.removeProblem(
                    auth,
                    getStringField(req.payload, "contestId"),
                    getStringField(req.payload, "problemId")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kContestUpdateStatus,
        authMiddleware_.protect(
            kStaffRoles,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return contestService_.updateStatus(
                    auth,
                    getStringField(req.payload, "contestId"),
                    getStringField(req.payload, "status")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kContestList,
        authMiddleware_.protect(
            {},
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return contestService_.listContests(auth).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kContestGet,
        authMiddleware_.protect(
            {},
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return contestService_.getContest(
                    auth,
                    getStringField(req.payload, "contestId")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kContestJoin,
        authMiddleware_.protect(
            kStudentOnly,
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return contestService_.joinContest(
                    auth,
                    getStringField(req.payload, "contestId")).toResponse(req.requestId);
            }));

    router.registerAction(
        protocol::Action::kContestGetProblems,
        authMiddleware_.protect(
            {},
            [this](const protocol::RequestPacket& req, const AuthContext& auth, const std::string& /*peerIp*/) {
                return contestService_.getContestProblems(
                    auth,
                    getStringField(req.payload, "contestId")).toResponse(req.requestId);
            }));
}

} // namespace codearena::server
