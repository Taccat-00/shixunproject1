#include "user_dao.h"
#include <sstream>
#include <iostream>

namespace TakeAwayPlatform {

UserDAO::UserDAO(std::unique_ptr<DatabaseHandler> db) : db(std::move(db)) {}

Json::Value UserDAO::findByUsername(const std::string& username) {
    std::stringstream ss;
    ss << "SELECT id, username, password_hash, phone, role, status, create_time FROM user WHERE username = '"
       << username << "'";
    return db->query(ss.str());
}

Json::Value UserDAO::findById(int64_t userId) {
    std::stringstream ss;
    ss << "SELECT id, username, password_hash, phone, role, status, create_time FROM user WHERE id = " << userId;
    return db->query(ss.str());
}

bool UserDAO::insert(const std::string& username, const std::string& passwordHash, const std::string& phone, int role) {
    std::stringstream ss;
    ss << "INSERT INTO user (username, password_hash, phone, role) VALUES ('"
       << username << "', '" << passwordHash << "', '" << phone << "', " << role << ")";
    return db->execute(ss.str());
}

bool UserDAO::updateStatus(int64_t userId, int status) {
    std::stringstream ss;
    ss << "UPDATE user SET status = " << status << " WHERE id = " << userId;
    return db->execute(ss.str());
}

Json::Value UserDAO::findAll(int page, int pageSize, const std::string& keyword) {
    std::stringstream ss;
    ss << "SELECT id, username, phone, role, status, create_time FROM user WHERE 1=1";
    if (!keyword.empty()) {
        ss << " AND (username LIKE '%" << keyword << "%' OR phone LIKE '%" << keyword << "%')";
    }
    ss << " LIMIT " << ((page - 1) * pageSize) << ", " << pageSize;
    return db->query(ss.str());
}

} // namespace TakeAwayPlatform
