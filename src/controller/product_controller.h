#pragma once
#include <httplib.h>
#include "db_handler.h"

namespace TakeAwayPlatform {

class ProductController {
public:
    explicit ProductController(DatabaseHandler* db) : db(db) {}

    void handleGetProductList(const httplib::Request& req, httplib::Response& res);
    void handleGetMerchantList(const httplib::Request& req, httplib::Response& res);

private:
    DatabaseHandler* db;
};

}
