#include "auth_middleware.h"
#include "jwt_utils.h"

namespace TakeAwayPlatform {

const std::string AuthMiddleware::JWT_SECRET = "TakeAwayPlatform2025SecretKey";

Json::Value AuthMiddleware::checkAuth(const httplib::Request& req, httplib::Response& res, int requiredRole) {
    Json::Value result;

    auto it = req.headers.find("Authorization");
    if (it == req.headers.end()) {
        result["valid"] = false;
        res.status = 401;
        Json::Value errorJson;
        errorJson["code"] = 401;
        errorJson["message"] = "Missing Authorization header";
        res.set_content(errorJson.toStyledString(), "application/json");
        return result;
    }

    std::string authHeader = it->second;
    const std::string bearerPrefix = "Bearer ";

    if (authHeader.size() < bearerPrefix.size() ||
        authHeader.substr(0, bearerPrefix.size()) != bearerPrefix) {
        result["valid"] = false;
        res.status = 401;
        Json::Value errorJson;
        errorJson["code"] = 401;
        errorJson["message"] = "Invalid Authorization header format, expected Bearer <token>";
        res.set_content(errorJson.toStyledString(), "application/json");
        return result;
    }

    std::string token = authHeader.substr(bearerPrefix.size());
    Json::Value verifyResult = JwtUtils::verifyToken(token, JWT_SECRET);

    if (!verifyResult["valid"].asBool()) {
        result["valid"] = false;
        res.status = 401;
        Json::Value errorJson;
        errorJson["code"] = 401;
        errorJson["message"] = "Invalid token: " + verifyResult.get("error", "unknown").asString();
        res.set_content(errorJson.toStyledString(), "application/json");
        return result;
    }

    if (requiredRole >= 0 && verifyResult["role"].asInt() != requiredRole) {
        result["valid"] = false;
        res.status = 403;
        Json::Value errorJson;
        errorJson["code"] = 403;
        errorJson["message"] = "Insufficient permissions";
        res.set_content(errorJson.toStyledString(), "application/json");
        return result;
    }

    result["valid"] = true;
    result["userId"] = verifyResult["userId"];
    result["role"] = verifyResult["role"];
    return result;
}

Json::Value AuthMiddleware::authenticate(const httplib::Request& req, httplib::Response& res) {
    return checkAuth(req, res, -1);
}

Json::Value AuthMiddleware::requireAdmin(const httplib::Request& req, httplib::Response& res) {
    return checkAuth(req, res, 2);
}

Json::Value AuthMiddleware::requireMerchant(const httplib::Request& req, httplib::Response& res) {
    return checkAuth(req, res, 1);
}

Json::Value AuthMiddleware::requireUser(const httplib::Request& req, httplib::Response& res) {
    return checkAuth(req, res, 0);
}

}
