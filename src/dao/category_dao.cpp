#include "category_dao.h"
#include <sstream>
#include <iostream>

namespace TakeAwayPlatform {

CategoryDAO::CategoryDAO(std::unique_ptr<DatabaseHandler> db) : db(std::move(db)) {}

Json::Value CategoryDAO::findAll() {
    std::stringstream ss;
    ss << "SELECT id, name, sort_order, create_time FROM category ORDER BY sort_order ASC";
    return db->query(ss.str());
}

bool CategoryDAO::insert(const std::string& name, int sortOrder) {
    std::stringstream ss;
    ss << "INSERT INTO category (name, sort_order) VALUES ('"
       << name << "', " << sortOrder << ")";
    return db->execute(ss.str());
}

bool CategoryDAO::update(int categoryId, const std::string& name, int sortOrder) {
    std::stringstream ss;
    ss << "UPDATE category SET name = '" << name
       << "', sort_order = " << sortOrder
       << " WHERE id = " << categoryId;
    return db->execute(ss.str());
}

bool CategoryDAO::deleteById(int categoryId) {
    std::stringstream ss;
    ss << "DELETE FROM category WHERE id = " << categoryId;
    return db->execute(ss.str());
}

int CategoryDAO::countProductByCategory(int categoryId) {
    std::stringstream ss;
    ss << "SELECT COUNT(*) as cnt FROM product WHERE category_id = " << categoryId;
    Json::Value result = db->query(ss.str());
    if (result.isArray() && result.size() > 0) {
        return result[0]["cnt"].asInt();
    }
    return 0;
}

} // namespace TakeAwayPlatform
