#pragma once

#include "common.h"
#include "db_handler.h"

namespace TakeAwayPlatform {

class OrderService {
public:
    explicit OrderService(DatabaseHandler* db) : db(db) {}

    Json::Value createOrder(int64_t userId, const Json::Value& requestData);
    Json::Value mockPay(int64_t userId, int64_t orderId);
    Json::Value getOrderList(int64_t userId, int role, int status = -1,
                             int page = 1, int pageSize = 20);
    Json::Value getOrderDetail(int64_t orderId);

private:
    DatabaseHandler* db;

    std::string escapeSql(const std::string& input);
};

} // namespace TakeAwayPlatform
