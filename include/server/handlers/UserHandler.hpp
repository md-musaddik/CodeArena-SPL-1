#pragma once

#include "server/AuthMiddleware.hpp"
#include "server/RequestRouter.hpp"
#include "server/services/UserService.hpp"

namespace codearena::server {

class UserHandler {
public:
    UserHandler(const UserService& userService, const AuthMiddleware& authMiddleware);

    void registerRoutes(RequestRouter& router) const;

private:
    const UserService& userService_;
    const AuthMiddleware& authMiddleware_;
};

} // namespace codearena::server
