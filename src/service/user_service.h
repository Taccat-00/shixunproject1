#pragma once

#include "common.h"
#include "db_handler.h"
#include <string>

namespace TakeAwayPlatform {

class UserService {
public:
    explicit UserService(DatabaseHandler* db) : db(db) {}

    Json::Value registerUser(const std::string& username, const std::string& password,
                             const std::string& phone, int role = 0);
    Json::Value login(const std::string& username, const std::string& password);
    Json::Value getUserInfo(int64_t userId);
    Json::Value getAllUsers(int page, int pageSize, const std::string& keyword = "");
    Json::Value freezeUser(int64_t userId, int status);

private:
    DatabaseHandler* db;

    std::string maskPhone(const std::string& phone);
    std::string escapeSql(const std::string& input);
};

} // namespace TakeAwayPlatform
