#pragma once
#include <httplib.h>
#include "db_handler.h"

namespace TakeAwayPlatform {

class UserController {
public:
    explicit UserController(DatabaseHandler* db) : db(db) {}

    void handleRegister(const httplib::Request& req, httplib::Response& res);
    void handleLogin(const httplib::Request& req, httplib::Response& res);
    void handleGetUserInfo(const httplib::Request& req, httplib::Response& res);

private:
    DatabaseHandler* db;
};

}
