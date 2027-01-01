#include "common/Packet.hpp"
#include "common/ProtocolCodec.hpp"
#include "common/TimeUtils.hpp"

#include <cstdint>
#include <gtest/gtest.h>
#include <string>

using codearena::protocol::ProtocolCodec;
using codearena::protocol::RequestPacket;
using codearena::protocol::ResponsePacket;
using codearena::protocol::StatusCode;

TEST(ProtocolCodecTest, EncodeAndDecodeRoundTrip) {
    RequestPacket req;
    req.requestId = "req-42";
    req.action = "PING";
    req.token = "";
    req.payload = {{"note", "hello"}};

    std::string err;
    auto frame = ProtocolCodec::encodeFrame(req.toJson(), err);
    ASSERT_TRUE(frame.has_value()) << err;
    ASSERT_GT(frame->size(), 4U);

    const std::uint32_t len = ProtocolCodec::decodeFrameLength(frame->data());
    ASSERT_EQ(len, frame->size() - 4U);

    auto decoded = ProtocolCodec::decodePayload(frame->data() + 4, len, err);
    ASSERT_TRUE(decoded.has_value()) << err;

    const RequestPacket roundTripped = RequestPacket::fromJson(*decoded);
    EXPECT_EQ(roundTripped.requestId, "req-42");
    EXPECT_EQ(roundTripped.action, "PING");
    EXPECT_EQ(roundTripped.payload["note"], "hello");
}

TEST(ProtocolCodecTest, RejectsMalformedJson) {
    const std::string garbage = "{not-valid-json";
    std::string err;
    auto decoded = ProtocolCodec::decodePayload(
        reinterpret_cast<const std::uint8_t*>(garbage.data()),
        garbage.size(),
        err);
    EXPECT_FALSE(decoded.has_value());
    EXPECT_FALSE(err.empty());
}

TEST(ProtocolCodecTest, RejectsOversizedFrame) {
    std::string huge(codearena::protocol::kMaxFrameBytes + 64, 'a');
    nlohmann::json body = {{"blob", huge}};
    std::string err;
    auto frame = ProtocolCodec::encodeFrame(body, err);
    EXPECT_FALSE(frame.has_value());
}

TEST(TimeUtilsTest, FormatsCountdownCorrectly) {
    EXPECT_EQ(codearena::TimeUtils::formatCountdown(0), "00:00:00");
    EXPECT_EQ(codearena::TimeUtils::formatCountdown(-50), "00:00:00");
    EXPECT_EQ(codearena::TimeUtils::formatCountdown(3661), "01:01:01");
}

TEST(PacketTest, ResponseErrorEnvelope) {
    const auto resp = ResponsePacket::failure("req-7", StatusCode::Forbidden, "Role denied");
    EXPECT_FALSE(resp.isOk());
    EXPECT_EQ(resp.code, 403);
    EXPECT_EQ(resp.status, "ERROR");
    EXPECT_EQ(resp.message, "Role denied");
}
