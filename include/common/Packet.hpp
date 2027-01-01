#pragma once

#include "common/ProtocolTypes.hpp"

#include <nlohmann/json.hpp>
#include <string>
#include <utility>

namespace codearena::protocol {

struct RequestPacket {
    std::string requestId;
    std::string action;
    std::string token;
    nlohmann::json payload = nlohmann::json::object();

    nlohmann::json toJson() const {
        return nlohmann::json{
            {"requestId", requestId},
            {"action", action},
            {"token", token},
            {"payload", payload.is_object() ? payload : nlohmann::json::object()}
        };
    }

    static RequestPacket fromJson(const nlohmann::json& j) {
        RequestPacket req;
        req.requestId = j.value("requestId", "");
        req.action = j.value("action", "");
        req.token = j.value("token", "");
        if (j.contains("payload") && j["payload"].is_object()) {
            req.payload = j["payload"];
        }
        return req;
    }
};

struct ResponsePacket {
    std::string requestId;
    std::string status = "OK";
    int code = static_cast<int>(StatusCode::Ok);
    std::string message;
    nlohmann::json data = nlohmann::json::object();

    bool isOk() const noexcept { return status == "OK"; }

    static ResponsePacket ok(
        const std::string& reqId,
        const std::string& msg,
        nlohmann::json responseData = nlohmann::json::object(),
        StatusCode statusCode = StatusCode::Ok) {
        ResponsePacket resp;
        resp.requestId = reqId;
        resp.status = "OK";
        resp.code = static_cast<int>(statusCode);
        resp.message = msg;
        resp.data = std::move(responseData);
        return resp;
    }

    static ResponsePacket failure(
        const std::string& reqId,
        StatusCode statusCode,
        const std::string& msg,
        nlohmann::json responseData = nlohmann::json::object()) {
        ResponsePacket resp;
        resp.requestId = reqId;
        resp.status = "ERROR";
        resp.code = static_cast<int>(statusCode);
        resp.message = msg;
        resp.data = std::move(responseData);
        return resp;
    }

    nlohmann::json toJson() const {
        return nlohmann::json{
            {"requestId", requestId},
            {"status", status},
            {"code", code},
            {"message", message},
            {"data", data.is_null() ? nlohmann::json::object() : data}
        };
    }

    static ResponsePacket fromJson(const nlohmann::json& j) {
        ResponsePacket resp;
        resp.requestId = j.value("requestId", "");
        resp.status = j.value("status", "ERROR");
        resp.code = j.value("code", static_cast<int>(StatusCode::InternalError));
        resp.message = j.value("message", "");
        if (j.contains("data")) {
            resp.data = j["data"];
        }
        return resp;
    }
};

} // namespace codearena::protocol
