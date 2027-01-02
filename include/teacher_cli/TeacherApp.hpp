#pragma once

#include "common/Packet.hpp"
#include "common/models/User.hpp"
#include "network/TCPClient.hpp"

#include <cstdint>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

namespace codearena::teacher_cli {

class TeacherApp {
public:
    TeacherApp(std::string host, std::uint16_t port);

    int run();

    std::optional<protocol::ResponsePacket> sendRequest(
        const std::string& action,
        const nlohmann::json& payload = nlohmann::json::object(),
        bool attachToken = false);

    // Attaches requestId and sessionToken_. If the server returns 401 or a 403
    // indicating a suspended account, clears the local session, notifies the user,
    // and returns std::nullopt.
    std::optional<protocol::ResponsePacket> sendAuthorizedRequest(
        const std::string& action,
        const nlohmann::json& payload = nlohmann::json::object());

    void handlePing();

    bool hasSession() const noexcept { return !sessionToken_.empty() && currentUser_.has_value(); }
    const std::string& sessionToken() const noexcept { return sessionToken_; }
    const std::optional<models::User>& currentUser() const noexcept { return currentUser_; }

    void setSession(std::string token, models::User user);
    void setCurrentUser(models::User user);
    void clearSession();

    static std::string trim(const std::string& input);
    static std::string toUpperAscii(const std::string& input);

private:
    void showPreLoginMenu();
    void showAuthenticatedDashboard();

    network::TCPClient client_;
    std::string sessionToken_;
    std::optional<models::User> currentUser_;
    bool running_ = true;
};

} // namespace codearena::teacher_cli
