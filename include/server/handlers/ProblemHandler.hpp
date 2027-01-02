#pragma once

#include "server/AuthMiddleware.hpp"
#include "server/RequestRouter.hpp"
#include "server/services/ProblemService.hpp"

namespace codearena::server {

class ProblemHandler {
public:
    ProblemHandler(const ProblemService& problemService, const AuthMiddleware& authMiddleware);

    void registerRoutes(RequestRouter& router) const;

private:
    const ProblemService& problemService_;
    const AuthMiddleware& authMiddleware_;
};

} // namespace codearena::server
