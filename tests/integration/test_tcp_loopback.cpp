#include "common/IdGenerator.hpp"
#include "common/ProtocolTypes.hpp"
#include "network/TCPClient.hpp"
#include "network/TCPServer.hpp"
#include "platform/SocketUtils.hpp"

#include <cstdint>
#include <gtest/gtest.h>
#include <thread>

using codearena::network::TCPClient;
using codearena::network::TCPServer;
using codearena::protocol::RequestPacket;
using codearena::protocol::ResponsePacket;
using codearena::protocol::StatusCode;

TEST(TCPLoopbackTest, PingAndBackToBackRequestsSucceed) {
    codearena::platform::SocketInitializer sockInit;
    ASSERT_TRUE(sockInit.isInitialized());

    // Port 0 lets the OS assign an available ephemeral port safely.
    TCPServer server("127.0.0.1", 0);
    server.setRequestHandler(
        [](const RequestPacket& req, const std::string& /*peerIp*/) {
            if (req.action == codearena::protocol::Action::kPing) {
                return ResponsePacket::ok(req.requestId, "pong", {{"echo", req.payload}});
            }
            return ResponsePacket::failure(req.requestId, StatusCode::NotFound, "Unknown action");
        });

    std::string err;
    ASSERT_TRUE(server.bindAndStart(err)) << err;
    const std::uint16_t port = server.boundPort();
    ASSERT_NE(port, 0U);

    std::thread acceptThread([&server]() { server.runAcceptLoop(); });

    TCPClient client("127.0.0.1", port);
    ASSERT_TRUE(client.connectToServer(err)) << err;

    for (int i = 0; i < 5; ++i) {
        RequestPacket req;
        req.requestId = codearena::IdGenerator::nextRequestId();
        req.action = codearena::protocol::Action::kPing;
        req.payload = {{"seq", i}};

        auto resp = client.sendRequest(req, err);
        ASSERT_TRUE(resp.has_value()) << err;
        EXPECT_TRUE(resp->isOk());
        EXPECT_EQ(resp->requestId, req.requestId);
        EXPECT_EQ(resp->data["echo"]["seq"], i);
    }

    client.disconnect();
    server.stop();
    acceptThread.join();
}
