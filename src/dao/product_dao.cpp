#include "product_dao.h"
#include <sstream>
#include <iostream>

namespace TakeAwayPlatform {

ProductDAO::ProductDAO(std::unique_ptr<DatabaseHandler> db) : db(std::move(db)) {}

Json::Value ProductDAO::findById(int64_t productId) {
    std::stringstream ss;
    ss << "SELECT p.*, c.name as category_name, m.shop_name "
       << "FROM product p "
       << "JOIN category c ON p.category_id = c.id "
       << "JOIN merchant m ON p.merchant_id = m.id "
       << "WHERE p.id = " << productId;
    return db->query(ss.str());
}

Json::Value ProductDAO::findByMerchant(int64_t merchantId, int categoryId, int page, int pageSize) {
    std::stringstream ss;
    ss << "SELECT p.*, c.name as category_name, m.shop_name "
       << "FROM product p "
       << "JOIN category c ON p.category_id = c.id "
       << "JOIN merchant m ON p.merchant_id = m.id "
       << "WHERE p.merchant_id = " << merchantId;
    if (categoryId > 0) {
        ss << " AND p.category_id = " << categoryId;
    }
    ss << " ORDER BY p.id DESC "
       << "LIMIT " << ((page - 1) * pageSize) << ", " << pageSize;
    return db->query(ss.str());
}

Json::Value ProductDAO::findByCategory(int categoryId) {
    std::stringstream ss;
    ss << "SELECT p.*, c.name as category_name, m.shop_name "
       << "FROM product p "
       << "JOIN category c ON p.category_id = c.id "
       << "JOIN merchant m ON p.merchant_id = m.id "
       << "WHERE p.category_id = " << categoryId
       << " AND p.status = 1";
    return db->query(ss.str());
}

bool ProductDAO::insert(int64_t merchantId, int categoryId, const std::string& name, int price, int stock) {
    std::stringstream ss;
    ss << "INSERT INTO product (merchant_id, category_id, name, price, stock, status) VALUES ("
       << merchantId << ", " << categoryId << ", '" << name << "', "
       << price << ", " << stock << ", 1)";
    return db->execute(ss.str());
}

bool ProductDAO::update(int64_t productId, int price, int stock, int status) {
    std::stringstream ss;
    ss << "UPDATE product SET price = " << price
       << ", stock = " << stock
       << ", status = " << status
       << " WHERE id = " << productId;
    return db->execute(ss.str());
}

bool ProductDAO::updateStatus(int64_t productId, int status) {
    std::stringstream ss;
    ss << "UPDATE product SET status = " << status << " WHERE id = " << productId;
    return db->execute(ss.str());
}

Json::Value ProductDAO::findAll(int page, int pageSize) {
    std::stringstream ss;
    ss << "SELECT p.*, c.name as category_name, m.shop_name "
       << "FROM product p "
       << "JOIN category c ON p.category_id = c.id "
       << "JOIN merchant m ON p.merchant_id = m.id "
       << "ORDER BY p.id DESC "
       << "LIMIT " << ((page - 1) * pageSize) << ", " << pageSize;
    return db->query(ss.str());
}

int ProductDAO::countByCategory(int categoryId) {
    std::stringstream ss;
    ss << "SELECT COUNT(*) as cnt FROM product WHERE category_id = " << categoryId;
    Json::Value result = db->query(ss.str());
    if (result.isArray() && result.size() > 0) {
        return result[0]["cnt"].asInt();
    }
    return 0;
}

} // namespace TakeAwayPlatform
