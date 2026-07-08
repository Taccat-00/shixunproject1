#pragma once
#include <httplib.h>
#include "db_handler.h"

namespace TakeAwayPlatform {

class OrderController {
public:
    explicit OrderController(DatabaseHandler* db) : db(db) {}

    void handleCreateOrder(const httplib::Request& req, httplib::Response& res);
    void handleMockPay(const httplib::Request& req, httplib::Response& res);
    void handleGetOrderList(const httplib::Request& req, httplib::Response& res);
    void handleGetOrderDetail(const httplib::Request& req, httplib::Response& res);

private:
    DatabaseHandler* db;
};

}
