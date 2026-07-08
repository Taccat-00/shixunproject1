#include "merchant_dao.h"
#include <sstream>
#include <iostream>

namespace TakeAwayPlatform {

MerchantDAO::MerchantDAO(std::unique_ptr<DatabaseHandler> db) : db(std::move(db)) {}

Json::Value MerchantDAO::findById(int64_t merchantId) {
    std::stringstream ss;
    ss << "SELECT id, user_id, shop_name, status, create_time FROM merchant WHERE id = " << merchantId;
    return db->query(ss.str());
}

Json::Value MerchantDAO::findByUserId(int64_t userId) {
    std::stringstream ss;
    ss << "SELECT id, user_id, shop_name, status, create_time FROM merchant WHERE user_id = " << userId;
    return db->query(ss.str());
}

bool MerchantDAO::insert(int64_t userId, const std::string& shopName) {
    std::stringstream ss;
    ss << "INSERT INTO merchant (user_id, shop_name, status) VALUES ("
       << userId << ", '" << shopName << "', 0)";
    return db->execute(ss.str());
}

bool MerchantDAO::updateStatus(int64_t merchantId, int status) {
    std::stringstream ss;
    ss << "UPDATE merchant SET status = " << status << " WHERE id = " << merchantId;
    return db->execute(ss.str());
}

Json::Value MerchantDAO::findAll(int page, int pageSize) {
    std::stringstream ss;
    ss << "SELECT m.id, m.user_id, m.shop_name, m.status, u.username "
       << "FROM merchant m JOIN user u ON m.user_id = u.id "
       << "LIMIT " << ((page - 1) * pageSize) << ", " << pageSize;
    return db->query(ss.str());
}

} // namespace TakeAwayPlatform
