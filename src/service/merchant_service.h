#pragma once

#include "common.h"
#include "db_handler.h"

namespace TakeAwayPlatform {

class MerchantService {
public:
    explicit MerchantService(DatabaseHandler* db) : db(db) {}

    Json::Value acceptOrder(int64_t merchantId, int64_t orderId);
    Json::Value rejectOrder(int64_t merchantId, int64_t orderId, const std::string& reason);
    Json::Value getOrderList(int64_t merchantId, int status = -1,
                             int page = 1, int pageSize = 20);
    Json::Value updateProduct(int64_t merchantId, int64_t productId, const Json::Value& data);
    Json::Value addProduct(int64_t merchantId, const Json::Value& data);
    Json::Value getProductList(int64_t merchantId, int page = 1, int pageSize = 20);

private:
    DatabaseHandler* db;

    std::string escapeSql(const std::string& input);
};

} // namespace TakeAwayPlatform
