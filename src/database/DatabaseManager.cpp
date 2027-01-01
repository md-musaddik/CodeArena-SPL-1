#include "database/DatabaseManager.hpp"

#include "common/Logger.hpp"

#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <chrono>
#include <mongocxx/client.hpp>
#include <mongocxx/collection.hpp>
#include <mongocxx/database.hpp>
#include <mongocxx/exception/exception.hpp>
#include <mongocxx/instance.hpp>
#include <mongocxx/options/index.hpp>
#include <mongocxx/uri.hpp>
#include <stdexcept>

namespace codearena::db {

using bsoncxx::builder::basic::kvp;
using bsoncxx::builder::basic::make_document;

void DatabaseManager::ensureDriverInitialized() {
    static mongocxx::instance instance{};
    (void)instance;
}

bool DatabaseManager::connect(
    const std::string& connectionUri,
    const std::string& dbName,
    std::string& errorOut) {
    if (connectionUri.empty()) {
        errorOut = "CODEARENA_MONGODB_URI is empty. Copy .env.example to .env and configure MongoDB Atlas URI.";
        return false;
    }

    try {
        ensureDriverInitialized();
        mongocxx::uri uri{connectionUri};
        pool_ = std::make_unique<mongocxx::pool>(uri);
        dbName_ = dbName;

        if (!ping(errorOut)) {
            pool_.reset();
            return false;
        }
        Logger::info("Connected to MongoDB database: " + dbName_);
        return true;
    } catch (const std::exception& ex) {
        pool_.reset();
        errorOut = std::string("MongoDB connection failed: ") + ex.what();
        return false;
    }
}

mongocxx::pool::entry DatabaseManager::acquireClient() const {
    if (!pool_) {
        throw std::runtime_error("DatabaseManager::acquireClient() called before connect()");
    }
    return pool_->acquire();
}

bool DatabaseManager::ping(std::string& errorOut) const {
    if (!pool_) {
        errorOut = "Database pool is not initialized";
        return false;
    }
    try {
        auto client = pool_->acquire();
        auto db = (*client)[dbName_];
        db.run_command(make_document(kvp("ping", 1)));
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("MongoDB ping failed: ") + ex.what();
        return false;
    }
}

bool DatabaseManager::ensureIndexes(std::string& errorOut) const {
    if (!pool_) {
        errorOut = "Database pool is not initialized";
        return false;
    }

    try {
        auto client = pool_->acquire();
        auto db = (*client)[dbName_];

        mongocxx::options::index uniqueOpts{};
        uniqueOpts.unique(true);

        mongocxx::options::index uniqueSparseOpts{};
        uniqueSparseOpts.unique(true);
        uniqueSparseOpts.sparse(true);

        mongocxx::options::index ttlOpts{};
        ttlOpts.expire_after(std::chrono::seconds(0));

        // 1. users
        auto users = db["users"];
        users.create_index(make_document(kvp("userId", 1)), uniqueOpts);
        users.create_index(make_document(kvp("username", 1)), uniqueOpts);
        users.create_index(make_document(kvp("studentId", 1)), uniqueSparseOpts);

        // 2. sessions (with TTL expiration)
        auto sessions = db["sessions"];
        sessions.create_index(make_document(kvp("token", 1)), uniqueOpts);
        sessions.create_index(make_document(kvp("userId", 1)));
        sessions.create_index(make_document(kvp("expiresAt", 1)), ttlOpts);

        // 3. problems
        auto problems = db["problems"];
        problems.create_index(make_document(kvp("problemId", 1)), uniqueOpts);
        problems.create_index(make_document(kvp("createdBy", 1)));

        // 4. contests
        auto contests = db["contests"];
        contests.create_index(make_document(kvp("contestId", 1)), uniqueOpts);
        contests.create_index(make_document(kvp("createdBy", 1)));
        contests.create_index(make_document(kvp("startTime", 1)));

        // 5. drafts
        auto drafts = db["drafts"];
        drafts.create_index(
            make_document(kvp("userId", 1), kvp("contestId", 1), kvp("problemId", 1)),
            uniqueOpts);

        // 6. submissions
        auto submissions = db["submissions"];
        submissions.create_index(make_document(kvp("submissionId", 1)), uniqueOpts);
        submissions.create_index(make_document(kvp("contestId", 1), kvp("submittedAt", -1)));
        submissions.create_index(make_document(kvp("userId", 1), kvp("submittedAt", -1)));

        // 7. activity_logs
        auto logs = db["activity_logs"];
        logs.create_index(make_document(kvp("contestId", 1), kvp("timestamp", -1)));
        logs.create_index(make_document(kvp("userId", 1), kvp("timestamp", -1)));

        Logger::info("Verified all MongoDB collection indexes across 7 collections.");
        return true;
    } catch (const std::exception& ex) {
        errorOut = std::string("Failed to create MongoDB indexes: ") + ex.what();
        return false;
    }
}

} // namespace codearena::db
