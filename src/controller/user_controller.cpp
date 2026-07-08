#include "user_controller.h"
#include "user_service.h"
#include "auth_middleware.h"
#include <json/json.h>
#include <sstream>

namespace TakeAwayPlatform {

static Json::Value parseBody(const std::string& body) {
    Json::Value root;
    Json::CharReaderBuilder builder;
    std::string errors;
    std::istringstream stream(body);
    if (!Json::parseFromStream(builder, stream, &root, &errors)) {
        throw std::runtime_error("JSON parse error: " + errors);
    }
    return root;
}

void UserController::handleRegister(const httplib::Request& req, httplib::Response& res) {
    Json::Value body = parseBody(req.body);

    std::string username = body.get("username", "").asString();
    std::string password = body.get("password", "").asString();
    std::string phone = body.get("phone", "").asString();

    UserService service(db);
    Json::Value result = service.registerUser(username, password, phone);
    res.set_content(result.toStyledString(), "application/json");
}

void UserController::handleLogin(const httplib::Request& req, httplib::Response& res) {
    Json::Value body = parseBody(req.body);

    std::string username = body.get("username", "").asString();
    std::string password = body.get("password", "").asString();

    UserService service(db);
    Json::Value result = service.login(username, password);
    res.set_content(result.toStyledString(), "application/json");
}

void UserController::handleGetUserInfo(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::authenticate(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t userId = authResult["userId"].asInt64();

    UserService service(db);
    Json::Value result = service.getUserInfo(userId);
    res.set_content(result.toStyledString(), "application/json");
}

}
