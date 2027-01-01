#include "common/ProtocolCodec.hpp"
#include "platform/SocketUtils.hpp"

#include <cstring>

namespace codearena::protocol {

std::optional<std::vector<std::uint8_t>> ProtocolCodec::encodeFrame(
    const nlohmann::json& body,
    std::string& errorOut) {
    const std::string serialized = body.dump();
    if (serialized.empty()) {
        errorOut = "Cannot encode empty JSON payload";
        return std::nullopt;
    }
    if (serialized.size() > kMaxFrameBytes) {
        errorOut = "Payload exceeds maximum frame size (4 MiB)";
        return std::nullopt;
    }

    const auto payloadLen = static_cast<std::uint32_t>(serialized.size());
    std::vector<std::uint8_t> frame(4 + serialized.size());
    frame[0] = static_cast<std::uint8_t>((payloadLen >> 24) & 0xFFU);
    frame[1] = static_cast<std::uint8_t>((payloadLen >> 16) & 0xFFU);
    frame[2] = static_cast<std::uint8_t>((payloadLen >> 8) & 0xFFU);
    frame[3] = static_cast<std::uint8_t>(payloadLen & 0xFFU);
    std::memcpy(frame.data() + 4, serialized.data(), serialized.size());
    return frame;
}

std::uint32_t ProtocolCodec::decodeFrameLength(const std::uint8_t header[4]) {
    return (static_cast<std::uint32_t>(header[0]) << 24) |
           (static_cast<std::uint32_t>(header[1]) << 16) |
           (static_cast<std::uint32_t>(header[2]) << 8) |
           static_cast<std::uint32_t>(header[3]);
}

std::optional<nlohmann::json> ProtocolCodec::decodePayload(
    const std::uint8_t* data,
    std::size_t length,
    std::string& errorOut) {
    if (length == 0 || length > kMaxFrameBytes) {
        errorOut = "Invalid frame payload length: " + std::to_string(length);
        return std::nullopt;
    }
    try {
        auto parsed = nlohmann::json::parse(data, data + length);
        if (!parsed.is_object()) {
            errorOut = "Protocol payload must be a JSON object";
            return std::nullopt;
        }
        return parsed;
    } catch (const std::exception& ex) {
        errorOut = std::string("Malformed JSON payload: ") + ex.what();
        return std::nullopt;
    }
}

bool ProtocolCodec::sendJson(
    platform::SocketHandle sock,
    const nlohmann::json& body,
    std::string& errorOut) {
    auto frame = encodeFrame(body, errorOut);
    if (!frame.has_value()) {
        return false;
    }
    if (!platform::sendAll(sock, frame->data(), frame->size())) {
        errorOut = "Socket send failed: " + platform::getLastSocketErrorString();
        return false;
    }
    return true;
}

std::optional<nlohmann::json> ProtocolCodec::recvJson(
    platform::SocketHandle sock,
    std::string& errorOut) {
    std::uint8_t header[4] = {};
    if (!platform::recvAll(sock, header, sizeof(header))) {
        errorOut = "Connection closed or read error while reading frame header";
        return std::nullopt;
    }

    const std::uint32_t payloadLen = decodeFrameLength(header);
    if (payloadLen == 0 || payloadLen > kMaxFrameBytes) {
        errorOut = "Rejected frame with invalid length: " + std::to_string(payloadLen);
        return std::nullopt;
    }

    std::vector<std::uint8_t> payload(payloadLen);
    if (!platform::recvAll(sock, payload.data(), payload.size())) {
        errorOut = "Connection closed or read error while reading frame payload";
        return std::nullopt;
    }

    return decodePayload(payload.data(), payload.size(), errorOut);
}

} // namespace codearena::protocol
