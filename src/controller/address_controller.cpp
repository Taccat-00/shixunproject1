#include "address_controller.h"
#include "address_service.h"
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

void AddressController::handleGetList(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::authenticate(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t userId = authResult["userId"].asInt64();

    AddressService service(db);
    Json::Value result = service.getAddressList(userId);
    res.set_content(result.toStyledString(), "application/json");
}

void AddressController::handleAdd(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::authenticate(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t userId = authResult["userId"].asInt64();

    Json::Value data = parseBody(req.body);

    AddressService service(db);
    Json::Value result = service.addAddress(userId, data);
    res.set_content(result.toStyledString(), "application/json");
}

void AddressController::handleUpdate(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::authenticate(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t userId = authResult["userId"].asInt64();

    Json::Value data = parseBody(req.body);
    int64_t addressId = data.get("addressId", 0).asInt64();

    AddressService service(db);
    Json::Value result = service.updateAddress(userId, addressId, data);
    res.set_content(result.toStyledString(), "application/json");
}

void AddressController::handleDelete(const httplib::Request& req, httplib::Response& res) {
    Json::Value authResult = AuthMiddleware::authenticate(req, res);
    if (!authResult["valid"].asBool()) {
        return;
    }

    int64_t userId = authResult["userId"].asInt64();

    int64_t addressId = 0;
    if (req.has_param("addressId")) {
        addressId = std::stoll(req.get_param_value("addressId"));
    }

    AddressService service(db);
    Json::Value result = service.deleteAddress(userId, addressId);
    res.set_content(result.toStyledString(), "application/json");
}

}
