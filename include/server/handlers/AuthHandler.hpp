#pragma once

#include "server/AuthMiddleware.hpp"
#include "server/RequestRouter.hpp"
#include "server/services/AuthService.hpp"

namespace codearena::server {

class AuthHandler {
public:
    AuthHandler(const AuthService& authService, const AuthMiddleware& authMiddleware);

    void registerRoutes(RequestRouter& router) const;

private:
    const AuthService& authService_;
    const AuthMiddleware& authMiddleware_;
};

} // namespace codearena::server
