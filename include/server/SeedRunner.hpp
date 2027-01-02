#pragma once

#include "common/EnvConfig.hpp"
#include "database/UserRepository.hpp"

#include <string>

namespace codearena::server {

class SeedRunner {
public:
    // Idempotently creates the initial ADMIN account defined in .env if absent.
    static bool seedInitialAdmin(
        const ServerConfig& config,
        const db::UserRepository& userRepo,
        std::string& errorOut);
};

} // namespace codearena::server
