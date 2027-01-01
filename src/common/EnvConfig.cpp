#include "common/EnvConfig.hpp"

#include <cstdlib>
#include <fstream>
#include <sstream>

namespace codearena {

namespace {
std::string trim(const std::string& input) {
    const std::size_t start = input.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    const std::size_t end = input.find_last_not_of(" \t\r\n");
    return input.substr(start, end - start + 1);
}

std::string stripQuotes(const std::string& value) {
    if (value.size() >= 2 &&
        ((value.front() == '"' && value.back() == '"') ||
         (value.front() == '\'' && value.back() == '\''))) {
        return value.substr(1, value.size() - 2);
    }
    return value;
}
} // namespace

std::unordered_map<std::string, std::string> EnvConfig::parseDotEnvFile(const std::string& path) {
    std::unordered_map<std::string, std::string> vars;
    std::ifstream file(path);
    if (!file.is_open()) {
        return vars;
    }

    std::string line;
    while (std::getline(file, line)) {
        const std::string trimmed = trim(line);
        if (trimmed.empty() || trimmed[0] == '#') {
            continue;
        }
        const std::size_t eqPos = trimmed.find('=');
        if (eqPos == std::string::npos) {
            continue;
        }
        const std::string key = trim(trimmed.substr(0, eqPos));
        const std::string val = stripQuotes(trim(trimmed.substr(eqPos + 1)));
        if (!key.empty()) {
            vars[key] = val;
        }
    }
    return vars;
}

std::string EnvConfig::getSetting(
    const std::unordered_map<std::string, std::string>& fileVars,
    const std::string& key,
    const std::string& defaultValue) {
    if (const char* osVal = std::getenv(key.c_str()); osVal != nullptr && osVal[0] != '\0') {
        return std::string(osVal);
    }
    if (auto it = fileVars.find(key); it != fileVars.end() && !it->second.empty()) {
        return it->second;
    }
    return defaultValue;
}

ServerConfig EnvConfig::load(const std::string& envFilePath) {
    const auto vars = parseDotEnvFile(envFilePath);
    ServerConfig cfg;

    cfg.serverHost = getSetting(vars, "CODEARENA_SERVER_HOST", cfg.serverHost);
    const std::string portStr = getSetting(vars, "CODEARENA_SERVER_PORT", "8080");
    try {
        const int p = std::stoi(portStr);
        if (p > 0 && p <= 65535) {
            cfg.serverPort = static_cast<std::uint16_t>(p);
        }
    } catch (...) {
        cfg.serverPort = 8080;
    }

    cfg.mongodbUri = getSetting(vars, "CODEARENA_MONGODB_URI", "");
    cfg.dbName = getSetting(vars, "CODEARENA_DB_NAME", cfg.dbName);
    cfg.teacherInviteCode = getSetting(vars, "CODEARENA_TEACHER_INVITE_CODE", cfg.teacherInviteCode);
    cfg.adminUsername = getSetting(vars, "CODEARENA_ADMIN_USERNAME", cfg.adminUsername);
    cfg.adminPassword = getSetting(vars, "CODEARENA_ADMIN_PASSWORD", cfg.adminPassword);

    const std::string ttlStr = getSetting(vars, "CODEARENA_SESSION_TTL_HOURS", "12");
    try {
        const int ttl = std::stoi(ttlStr);
        if (ttl > 0 && ttl <= 168) {
            cfg.sessionTtlHours = ttl;
        }
    } catch (...) {
        cfg.sessionTtlHours = 12;
    }

    cfg.judgeWorkDir = getSetting(vars, "CODEARENA_JUDGE_WORK_DIR", cfg.judgeWorkDir);
    cfg.compilerPath = getSetting(vars, "CODEARENA_COMPILER_PATH", cfg.compilerPath);
    return cfg;
}

} // namespace codearena
