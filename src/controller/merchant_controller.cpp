#include "merchant_controller.h"
#include "merchant_service.h"
#include "auth_middleware.h"
#include <json/json.h>
#include <sstream>
#include <stdexcept>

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

int64_t MerchantController::getMerchantId(int64_t userId) {
    std::string sql = "SELECT id FROM merchant WHERE user_id = " + std::to_string(userId);
    Json::Value result = db->query(sql);
    if (result.empty() || !result[0].isMember("id")) {
        throw std::runtime_error("Merchant not found for this user");
    }
    return result[0]["id"].asInt64();
}

void MerchantController::handleAcceptOrder(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireMerchant(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t userId = authResult["userId"].asInt64();
    int64_t merchantId = getMerchantId(userId);

    Json::Value body = parseBody(req.body);
    int64_t orderId = body.get("orderId", 0).asInt64();

    MerchantService service(db);
    Json::Value result = service.acceptOrder(merchantId, orderId);
    res.set_content(result.toStyledString(), "application/json");
}

void MerchantController::handleRejectOrder(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireMerchant(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t userId = authResult["userId"].asInt64();
    int64_t merchantId = getMerchantId(userId);

    Json::Value body = parseBody(req.body);
    int64_t orderId = body.get("orderId", 0).asInt64();
    std::string reason = body.get("reason", "").asString();

    MerchantService service(db);
    Json::Value result = service.rejectOrder(merchantId, orderId, reason);
    res.set_content(result.toStyledString(), "application/json");
}

void MerchantController::handleGetOrderList(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireMerchant(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t userId = authResult["userId"].asInt64();
    int64_t merchantId = getMerchantId(userId);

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

    MerchantService service(db);
    Json::Value result = service.getOrderList(merchantId, status, page, pageSize);
    res.set_content(result.toStyledString(), "application/json");
}

void MerchantController::handleUpdateProduct(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireMerchant(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t userId = authResult["userId"].asInt64();
    int64_t merchantId = getMerchantId(userId);

    Json::Value data = parseBody(req.body);
    int64_t productId = data.get("productId", 0).asInt64();

    MerchantService service(db);
    Json::Value result = service.updateProduct(merchantId, productId, data);
    res.set_content(result.toStyledString(), "application/json");
}

void MerchantController::handleAddProduct(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireMerchant(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t userId = authResult["userId"].asInt64();
    int64_t merchantId = getMerchantId(userId);

    Json::Value data = parseBody(req.body);

    MerchantService service(db);
    Json::Value result = service.addProduct(merchantId, data);
    res.set_content(result.toStyledString(), "application/json");
}

void MerchantController::handleGetProductList(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireMerchant(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t userId = authResult["userId"].asInt64();
    int64_t merchantId = getMerchantId(userId);

    int page = 1;
    int pageSize = 20;

    if (req.has_param("page")) {
        page = std::stoi(req.get_param_value("page"));
    }
    if (req.has_param("pageSize")) {
        pageSize = std::stoi(req.get_param_value("pageSize"));
    }

    MerchantService service(db);
    Json::Value result = service.getProductList(merchantId, page, pageSize);
    res.set_content(result.toStyledString(), "application/json");
}

}
