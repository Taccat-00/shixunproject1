#pragma once

#include "common.h"
#include "db_handler.h"

namespace TakeAwayPlatform {

class ProductService {
public:
    explicit ProductService(DatabaseHandler* db) : db(db) {}

    Json::Value getProductList(int64_t merchantId = 0, int categoryId = 0,
                               int page = 1, int pageSize = 20);
    Json::Value getMerchantList(int page = 1, int pageSize = 20);
    Json::Value getProductById(int64_t productId);

private:
    DatabaseHandler* db;

    std::string escapeSql(const std::string& input);
};

} // namespace TakeAwayPlatform
