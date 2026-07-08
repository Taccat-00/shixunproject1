#pragma once

#include "common.h"
#include "db_handler.h"
#include <memory>

namespace TakeAwayPlatform {

class UserDAO {
public:
    explicit UserDAO(std::unique_ptr<DatabaseHandler> db);

    Json::Value findByUsername(const std::string& username);
    Json::Value findById(int64_t userId);
    bool insert(const std::string& username, const std::string& passwordHash, const std::string& phone, int role);
    bool updateStatus(int64_t userId, int status);
    Json::Value findAll(int page, int pageSize, const std::string& keyword = "");

private:
    std::unique_ptr<DatabaseHandler> db;
};

} // namespace TakeAwayPlatform
