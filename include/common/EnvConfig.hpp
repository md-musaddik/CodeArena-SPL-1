#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

namespace codearena {

struct ServerConfig {
    std::string serverHost = "0.0.0.0";
    std::uint16_t serverPort = 8080;
    std::string mongodbUri;
    std::string dbName = "codearena_dev";
    std::string teacherInviteCode = "SPL1-TEAM18-TEACHER-2026";
    std::string adminUsername = "admin";
    std::string adminPassword = "ChangeMeAdmin123!";
    int sessionTtlHours = 12;
    std::string judgeWorkDir = "/tmp/codearena_judge";
    std::string compilerPath = "g++";
};

class EnvConfig {
public:
    // Loads key=value pairs from .env (if present), overridden by real OS environment variables.
    static ServerConfig load(const std::string& envFilePath = ".env");

private:
    static std::unordered_map<std::string, std::string> parseDotEnvFile(const std::string& path);
    static std::string getSetting(
        const std::unordered_map<std::string, std::string>& fileVars,
        const std::string& key,
        const std::string& defaultValue);
};

} // namespace codearena
