#include "order_controller.h"
#include "order_service.h"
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

void OrderController::handleCreateOrder(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::authenticate(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t userId = authResult["userId"].asInt64();

    Json::Value body = parseBody(req.body);

    OrderService service(db);
    Json::Value result = service.createOrder(userId, body);
    res.set_content(result.toStyledString(), "application/json");
}

void OrderController::handleMockPay(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::authenticate(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t userId = authResult["userId"].asInt64();

    Json::Value body = parseBody(req.body);
    int64_t orderId = body.get("orderId", 0).asInt64();

    OrderService service(db);
    Json::Value result = service.mockPay(userId, orderId);
    res.set_content(result.toStyledString(), "application/json");
}

void OrderController::handleGetOrderList(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::authenticate(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t userId = authResult["userId"].asInt64();
    int role = authResult["role"].asInt();

    int status = -1;
    int page = 1;
    int pageSize = 20;

    if (req.has_param("status")) {
        status = std::stoi(req.get_param_value("status"));
    }
    if (req.has_param("page")) {
        page = std::stoi(req.get_param_value("page"));
    }
    if (req.has_param("pageSize")) {
        pageSize = std::stoi(req.get_param_value("pageSize"));
    }

    OrderService service(db);
    Json::Value result = service.getOrderList(userId, role, status, page, pageSize);
    res.set_content(result.toStyledString(), "application/json");
}

void OrderController::handleGetOrderDetail(const httplib::Request& req, httplib::Response& res) {
    int64_t orderId = 0;
    if (req.has_param("orderId")) {
        orderId = std::stoll(req.get_param_value("orderId"));
    }

    OrderService service(db);
    Json::Value result = service.getOrderDetail(orderId);
    res.set_content(result.toStyledString(), "application/json");
}

}
