#pragma once

#include "common.h"
#include "db_handler.h"
#include <memory>

namespace TakeAwayPlatform {

class OrderDAO {
public:
    explicit OrderDAO(std::unique_ptr<DatabaseHandler> db);

    Json::Value findById(int64_t orderId);
    bool create(int64_t orderId, int64_t userId, int64_t merchantId, int64_t addressId, int totalPrice, const Json::Value& items);
    bool updateStatus(int64_t orderId, int status, const std::string& reason = "");
    Json::Value findByUser(int64_t userId, int status = -1, int page = 1, int pageSize = 20);
    Json::Value findByMerchant(int64_t merchantId, int status = -1, int page = 1, int pageSize = 20);
    Json::Value findAll(int status = -1, int page = 1, int pageSize = 20);

    // 用于事务中的锁定库存
    Json::Value lockProductStock(int64_t productId);
    bool updateProductStock(int64_t productId, int quantity);
    bool insertOrderItem(int64_t orderId, int64_t productId, int quantity, int price);

private:
    std::unique_ptr<DatabaseHandler> db;
};

} // namespace TakeAwayPlatform
