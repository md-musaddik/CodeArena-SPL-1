#pragma once

#include "common/Packet.hpp"
#include "platform/PlatformDefs.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace codearena::protocol {

class ProtocolCodec {
public:
    // Encodes a JSON object into [4-byte big-endian length][UTF-8 JSON payload].
    static std::optional<std::vector<std::uint8_t>> encodeFrame(
        const nlohmann::json& body,
        std::string& errorOut);

    // Parses the 4-byte big-endian length prefix.
    static std::uint32_t decodeFrameLength(const std::uint8_t header[4]);

    // Decodes a complete raw payload buffer into JSON.
    static std::optional<nlohmann::json> decodePayload(
        const std::uint8_t* data,
        std::size_t length,
        std::string& errorOut);

    // High-level framed socket send/receive helpers.
    static bool sendJson(
        platform::SocketHandle sock,
        const nlohmann::json& body,
        std::string& errorOut);

    static std::optional<nlohmann::json> recvJson(
        platform::SocketHandle sock,
        std::string& errorOut);
};

} // namespace codearena::protocol
