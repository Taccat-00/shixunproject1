#include "order_dao.h"
#include <sstream>
#include <iostream>

namespace TakeAwayPlatform {

OrderDAO::OrderDAO(std::unique_ptr<DatabaseHandler> db) : db(std::move(db)) {}

Json::Value OrderDAO::findById(int64_t orderId) {
    std::stringstream ss;
    ss << "SELECT o.*, u.username, u.phone, m.shop_name "
       << "FROM orders o "
       << "JOIN user u ON o.user_id = u.id "
       << "JOIN merchant m ON o.merchant_id = m.id "
       << "WHERE o.id = " << orderId;
    return db->query(ss.str());
}

bool OrderDAO::create(int64_t orderId, int64_t userId, int64_t merchantId, int64_t addressId, int totalPrice, const Json::Value& items) {
    // 插入订单主记录
    std::stringstream ss;
    ss << "INSERT INTO orders (id, user_id, merchant_id, address_id, total_price, status) VALUES ("
       << orderId << ", " << userId << ", " << merchantId << ", " << addressId << ", " << totalPrice << ", 0)";
    if (!db->execute(ss.str())) {
        return false;
    }

    // 插入订单项并扣减库存
    for (Json::ArrayIndex i = 0; i < items.size(); ++i) {
        const Json::Value& item = items[i];
        int64_t productId = item["product_id"].asInt64();
        int quantity = item["quantity"].asInt();
        int price = item["price"].asInt();

        // 插入 order_item
        if (!insertOrderItem(orderId, productId, quantity, price)) {
            return false;
        }

        // 扣减库存
        if (!updateProductStock(productId, quantity)) {
            return false;
        }
    }

    return true;
}

bool OrderDAO::updateStatus(int64_t orderId, int status, const std::string& reason) {
    std::stringstream ss;
    ss << "UPDATE orders SET status = " << status;
    if (!reason.empty()) {
        ss << ", remark = CONCAT(IFNULL(remark, ''), ' " << reason << "')";
    }
    ss << " WHERE id = " << orderId;
    return db->execute(ss.str());
}

Json::Value OrderDAO::findByUser(int64_t userId, int status, int page, int pageSize) {
    std::stringstream ss;
    ss << "SELECT o.*, m.shop_name "
       << "FROM orders o "
       << "JOIN merchant m ON o.merchant_id = m.id "
       << "WHERE o.user_id = " << userId;
    if (status >= 0) {
        ss << " AND o.status = " << status;
    }
    ss << " ORDER BY o.create_time DESC "
       << "LIMIT " << ((page - 1) * pageSize) << ", " << pageSize;
    return db->query(ss.str());
}

Json::Value OrderDAO::findByMerchant(int64_t merchantId, int status, int page, int pageSize) {
    std::stringstream ss;
    ss << "SELECT o.*, u.username, u.phone "
       << "FROM orders o "
       << "JOIN user u ON o.user_id = u.id "
       << "WHERE o.merchant_id = " << merchantId;
    if (status >= 0) {
        ss << " AND o.status = " << status;
    }
    ss << " ORDER BY o.create_time DESC "
       << "LIMIT " << ((page - 1) * pageSize) << ", " << pageSize;
    return db->query(ss.str());
}

Json::Value OrderDAO::findAll(int status, int page, int pageSize) {
    std::stringstream ss;
    ss << "SELECT o.*, u.username, u.phone, m.shop_name "
       << "FROM orders o "
       << "JOIN user u ON o.user_id = u.id "
       << "JOIN merchant m ON o.merchant_id = m.id "
       << "WHERE 1=1";
    if (status >= 0) {
        ss << " AND o.status = " << status;
    }
    ss << " ORDER BY o.create_time DESC "
       << "LIMIT " << ((page - 1) * pageSize) << ", " << pageSize;
    return db->query(ss.str());
}

Json::Value OrderDAO::lockProductStock(int64_t productId) {
    std::stringstream ss;
    ss << "SELECT * FROM product WHERE id = " << productId << " FOR UPDATE";
    return db->query(ss.str());
}

bool OrderDAO::updateProductStock(int64_t productId, int quantity) {
    std::stringstream ss;
    ss << "UPDATE product SET stock = stock - " << quantity
       << " WHERE id = " << productId << " AND stock >= " << quantity;
    return db->execute(ss.str());
}

bool OrderDAO::insertOrderItem(int64_t orderId, int64_t productId, int quantity, int price) {
    std::stringstream ss;
    ss << "INSERT INTO order_item (order_id, product_id, quantity, price) VALUES ("
       << orderId << ", " << productId << ", " << quantity << ", " << price << ")";
    return db->execute(ss.str());
}

} // namespace TakeAwayPlatform
