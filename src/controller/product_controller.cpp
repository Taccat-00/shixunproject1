#include "product_controller.h"
#include "product_service.h"
#include <json/json.h>

namespace TakeAwayPlatform {

void ProductController::handleGetProductList(const httplib::Request& req, httplib::Response& res) {
    int64_t merchantId = 0;
    int categoryId = 0;
    int page = 1;
    int pageSize = 20;

    if (req.has_param("merchantId")) {
        merchantId = std::stoll(req.get_param_value("merchantId"));
    }
    if (req.has_param("categoryId")) {
        categoryId = std::stoi(req.get_param_value("categoryId"));
    }
    if (req.has_param("page")) {
        page = std::stoi(req.get_param_value("page"));
    }
    if (req.has_param("pageSize")) {
        pageSize = std::stoi(req.get_param_value("pageSize"));
    }

    ProductService service(db);
    Json::Value result = service.getProductList(merchantId, categoryId, page, pageSize);
    res.set_content(result.toStyledString(), "application/json");
}

void ProductController::handleGetMerchantList(const httplib::Request& req, httplib::Response& res) {
    int page = 1;
    int pageSize = 20;

    if (req.has_param("page")) {
        page = std::stoi(req.get_param_value("page"));
    }
    if (req.has_param("pageSize")) {
        pageSize = std::stoi(req.get_param_value("pageSize"));
    }

    ProductService service(db);
    Json::Value result = service.getMerchantList(page, pageSize);
    res.set_content(result.toStyledString(), "application/json");
}

}
