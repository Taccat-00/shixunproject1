#include "address_dao.h"
#include <sstream>
#include <iostream>

namespace TakeAwayPlatform {

AddressDAO::AddressDAO(std::unique_ptr<DatabaseHandler> db) : db(std::move(db)) {}

Json::Value AddressDAO::findByUser(int64_t userId) {
    std::stringstream ss;
    ss << "SELECT id, user_id, contact_name, phone, province, city, district, detail, is_default, create_time "
       << "FROM address WHERE user_id = " << userId
       << " ORDER BY is_default DESC, id DESC";
    return db->query(ss.str());
}

bool AddressDAO::insert(int64_t userId, const std::string& contactName, const std::string& phone,
                        const std::string& province, const std::string& city,
                        const std::string& district, const std::string& detail, int isDefault) {
    std::stringstream ss;
    ss << "INSERT INTO address (user_id, contact_name, phone, province, city, district, detail, is_default) VALUES ("
       << userId << ", '" << contactName << "', '" << phone << "', '"
       << province << "', '" << city << "', '" << district << "', '"
       << detail << "', " << isDefault << ")";
    return db->execute(ss.str());
}

bool AddressDAO::update(int64_t addressId, const std::string& contactName, const std::string& phone,
                        const std::string& province, const std::string& city,
                        const std::string& district, const std::string& detail, int isDefault) {
    std::stringstream ss;
    ss << "UPDATE address SET contact_name = '" << contactName
       << "', phone = '" << phone
       << "', province = '" << province
       << "', city = '" << city
       << "', district = '" << district
       << "', detail = '" << detail
       << "', is_default = " << isDefault
       << " WHERE id = " << addressId;
    return db->execute(ss.str());
}

bool AddressDAO::deleteById(int64_t addressId) {
    std::stringstream ss;
    ss << "DELETE FROM address WHERE id = " << addressId;
    return db->execute(ss.str());
}

bool AddressDAO::setDefault(int64_t userId, int64_t addressId) {
    // 先取消该用户所有地址的默认状态
    std::stringstream ss1;
    ss1 << "UPDATE address SET is_default = 0 WHERE user_id = " << userId;
    if (!db->execute(ss1.str())) {
        return false;
    }

    // 再设置指定地址为默认
    std::stringstream ss2;
    ss2 << "UPDATE address SET is_default = 1 WHERE id = " << addressId;
    return db->execute(ss2.str());
}

} // namespace TakeAwayPlatform
