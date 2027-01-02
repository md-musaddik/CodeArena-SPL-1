#pragma once

#include "common/Packet.hpp"

#include <nlohmann/json.hpp>
#include <string>
#include <utility>

namespace codearena::server {

struct ServiceResult {
    bool isSuccess = false;
    protocol::StatusCode code = protocol::StatusCode::Ok;
    std::string message;
    nlohmann::json data = nlohmann::json::object();

    static ServiceResult ok(
        const std::string& msg,
        nlohmann::json responseData = nlohmann::json::object(),
        protocol::StatusCode statusCode = protocol::StatusCode::Ok) {
        ServiceResult r;
        r.isSuccess = true;
        r.code = statusCode;
        r.message = msg;
        r.data = std::move(responseData);
        return r;
    }

    static ServiceResult created(
        const std::string& msg,
        nlohmann::json responseData = nlohmann::json::object()) {
        return ok(msg, std::move(responseData), protocol::StatusCode::Created);
    }

    static ServiceResult failure(
        protocol::StatusCode statusCode,
        const std::string& msg,
        nlohmann::json responseData = nlohmann::json::object()) {
        ServiceResult r;
        r.isSuccess = false;
        r.code = statusCode;
        r.message = msg;
        r.data = std::move(responseData);
        return r;
    }

    protocol::ResponsePacket toResponse(const std::string& requestId) const {
        if (isSuccess) {
            return protocol::ResponsePacket::ok(requestId, message, data, code);
        }
        return protocol::ResponsePacket::failure(requestId, code, message, data);
    }
};

} // namespace codearena::server
