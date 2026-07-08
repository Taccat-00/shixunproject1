#pragma once
#include <httplib.h>
#include "db_handler.h"

namespace TakeAwayPlatform {

class MerchantController {
public:
    explicit MerchantController(DatabaseHandler* db) : db(db) {}

    void handleAcceptOrder(const httplib::Request& req, httplib::Response& res);
    void handleRejectOrder(const httplib::Request& req, httplib::Response& res);
    void handleGetOrderList(const httplib::Request& req, httplib::Response& res);
    void handleUpdateProduct(const httplib::Request& req, httplib::Response& res);
    void handleAddProduct(const httplib::Request& req, httplib::Response& res);
    void handleGetProductList(const httplib::Request& req, httplib::Response& res);

private:
    DatabaseHandler* db;

    int64_t getMerchantId(int64_t userId);
};

}
