#pragma once
#include <string>
#include <httplib.h>
#include <json/json.h>

namespace TakeAwayPlatform {

class AuthMiddleware {
public:
    static const std::string JWT_SECRET;

    static Json::Value authenticate(const httplib::Request& req, httplib::Response& res);
    static Json::Value requireAdmin(const httplib::Request& req, httplib::Response& res);
    static Json::Value requireMerchant(const httplib::Request& req, httplib::Response& res);
    static Json::Value requireUser(const httplib::Request& req, httplib::Response& res);

private:
    static Json::Value checkAuth(const httplib::Request& req, httplib::Response& res, int requiredRole);
};

}
