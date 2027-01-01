#pragma once

#include <memory>
#include <mongocxx/pool.hpp>
#include <string>

namespace codearena::db {

// Thread-safe MongoDB manager built on a single mongocxx::instance and mongocxx::pool.
// Every server request thread MUST acquire a scoped client via acquireClient().
class DatabaseManager {
public:
    DatabaseManager() = default;
    ~DatabaseManager() = default;

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    bool connect(const std::string& connectionUri, const std::string& dbName, std::string& errorOut);
    bool ping(std::string& errorOut) const;
    bool ensureIndexes(std::string& errorOut) const;

    bool isConnected() const noexcept { return pool_ != nullptr; }
    const std::string& dbName() const noexcept { return dbName_; }

    mongocxx::pool::entry acquireClient() const;

private:
    static void ensureDriverInitialized();

    std::string dbName_;
    std::unique_ptr<mongocxx::pool> pool_;
};

} // namespace codearena::db
