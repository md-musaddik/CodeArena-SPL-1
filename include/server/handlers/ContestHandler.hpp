#pragma once

#include "server/AuthMiddleware.hpp"
#include "server/RequestRouter.hpp"
#include "server/services/ContestService.hpp"

namespace codearena::server {

class ContestHandler {
public:
    ContestHandler(const ContestService& contestService, const AuthMiddleware& authMiddleware);

    void registerRoutes(RequestRouter& router) const;

private:
    const ContestService& contestService_;
    const AuthMiddleware& authMiddleware_;
};

} // namespace codearena::server
