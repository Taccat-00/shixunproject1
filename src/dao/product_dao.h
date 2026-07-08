#pragma once

#include "common.h"
#include "db_handler.h"
#include <memory>

namespace TakeAwayPlatform {

class ProductDAO {
public:
    explicit ProductDAO(std::unique_ptr<DatabaseHandler> db);

    Json::Value findById(int64_t productId);
    Json::Value findByMerchant(int64_t merchantId, int categoryId = 0, int page = 1, int pageSize = 20);
    Json::Value findByCategory(int categoryId);
    bool insert(int64_t merchantId, int categoryId, const std::string& name, int price, int stock);
    bool update(int64_t productId, int price, int stock, int status);
    bool updateStatus(int64_t productId, int status);
    Json::Value findAll(int page, int pageSize);
    int countByCategory(int categoryId);

private:
    std::unique_ptr<DatabaseHandler> db;
};

} // namespace TakeAwayPlatform
