#include "admin_controller.h"
#include "admin_service.h"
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

// ==================== 商家管理 ====================

void AdminController::handleApproveMerchant(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    Json::Value body = parseBody(req.body);
    int64_t merchantId = body.get("merchantId", 0).asInt64();
    int status = body.get("status", 0).asInt();
    std::string reason = body.get("reason", "").asString();

    AdminService service(db);
    Json::Value result = service.approveMerchant(merchantId, status, reason);
    res.set_content(result.toStyledString(), "application/json");
}

void AdminController::handleGetMerchantList(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int page = 1;
    int pageSize = 20;

    if (req.has_param("page")) {
        page = std::stoi(req.get_param_value("page"));
    }
    if (req.has_param("pageSize")) {
        pageSize = std::stoi(req.get_param_value("pageSize"));
    }

    AdminService service(db);
    Json::Value result = service.getMerchantList(page, pageSize);
    res.set_content(result.toStyledString(), "application/json");
}

void AdminController::handleCloseMerchant(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    Json::Value body = parseBody(req.body);
    int64_t merchantId = body.get("merchantId", 0).asInt64();

    AdminService service(db);
    Json::Value result = service.closeMerchant(merchantId);
    res.set_content(result.toStyledString(), "application/json");
}

// ==================== 用户管理 ====================

void AdminController::handleGetUserList(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int page = 1;
    int pageSize = 20;
    std::string keyword;

    if (req.has_param("page")) {
        page = std::stoi(req.get_param_value("page"));
    }
    if (req.has_param("pageSize")) {
        pageSize = std::stoi(req.get_param_value("pageSize"));
    }
    if (req.has_param("keyword")) {
        keyword = req.get_param_value("keyword");
    }

    AdminService service(db);
    Json::Value result = service.getUserList(page, pageSize, keyword);
    res.set_content(result.toStyledString(), "application/json");
}

void AdminController::handleFreezeUser(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    Json::Value body = parseBody(req.body);
    int64_t userId = body.get("userId", 0).asInt64();
    int status = body.get("status", 0).asInt();

    AdminService service(db);
    Json::Value result = service.freezeUser(userId, status);
    res.set_content(result.toStyledString(), "application/json");
}

// ==================== 订单管理 ====================

void AdminController::handleGetOrderList(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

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

    AdminService service(db);
    Json::Value result = service.getOrderList(status, page, pageSize);
    res.set_content(result.toStyledString(), "application/json");
}

void AdminController::handleForceCancelOrder(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t operatorId = authResult["userId"].asInt64();

    Json::Value body = parseBody(req.body);
    int64_t orderId = body.get("orderId", 0).asInt64();
    std::string reason = body.get("reason", "").asString();

    AdminService service(db);
    Json::Value result = service.forceCancelOrder(orderId, reason, operatorId);
    res.set_content(result.toStyledString(), "application/json");
}

// ==================== 菜品管理 ====================

void AdminController::handleForceDownProduct(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    Json::Value body = parseBody(req.body);
    int64_t productId = body.get("productId", 0).asInt64();
    std::string reason = body.get("reason", "").asString();

    AdminService service(db);
    Json::Value result = service.forceDownProduct(productId, reason);
    res.set_content(result.toStyledString(), "application/json");
}

// ==================== 分类管理 ====================

void AdminController::handleGetCategoryList(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    AdminService service(db);
    Json::Value result = service.getCategoryList();
    res.set_content(result.toStyledString(), "application/json");
}

void AdminController::handleAddCategory(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    Json::Value body = parseBody(req.body);
    std::string name = body.get("name", "").asString();
    int sort = body.get("sort", 0).asInt();

    AdminService service(db);
    Json::Value result = service.addCategory(name, sort);
    res.set_content(result.toStyledString(), "application/json");
}

void AdminController::handleUpdateCategory(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    Json::Value body = parseBody(req.body);
    int id = body.get("id", 0).asInt();
    std::string name = body.get("name", "").asString();
    int sort = body.get("sort", 0).asInt();

    AdminService service(db);
    Json::Value result = service.updateCategory(id, name, sort);
    res.set_content(result.toStyledString(), "application/json");
}

void AdminController::handleDeleteCategory(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    Json::Value body = parseBody(req.body);
    int id = body.get("id", 0).asInt();

    AdminService service(db);
    Json::Value result = service.deleteCategory(id);
    res.set_content(result.toStyledString(), "application/json");
}

// ==================== 系统配置 ====================

void AdminController::handleGetConfigList(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    AdminService service(db);
    Json::Value result = service.getConfigList();
    res.set_content(result.toStyledString(), "application/json");
}

void AdminController::handleUpdateConfig(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    Json::Value body = parseBody(req.body);
    std::string key = body.get("key", "").asString();
    std::string value = body.get("value", "").asString();

    AdminService service(db);
    Json::Value result = service.updateConfig(key, value);
    res.set_content(result.toStyledString(), "application/json");
}

// ==================== 审计日志 ====================

void AdminController::handleGetLogList(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::requireAdmin(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int page = 1;
    int pageSize = 20;

    if (req.has_param("page")) {
        page = std::stoi(req.get_param_value("page"));
    }
    if (req.has_param("pageSize")) {
        pageSize = std::stoi(req.get_param_value("pageSize"));
    }

    AdminService service(db);
    Json::Value result = service.getLogList(page, pageSize);
    res.set_content(result.toStyledString(), "application/json");
}

}
