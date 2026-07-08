#include "address_service.h"
#include <sstream>

namespace TakeAwayPlatform {

std::string AddressService::escapeSql(const std::string& input) {
    std::string result;
    result.reserve(input.size() * 2);
    for (char c : input) {
        if (c == '\'' || c == '\\' || c == '\"') {
            result += '\\';
        }
        result += c;
    }
    return result;
}

Json::Value AddressService::getAddressList(int64_t userId) {
    Json::Value result;

    std::stringstream sql;
    sql << "SELECT id, user_id, contact, phone, detail, is_default "
        << "FROM address WHERE user_id = " << userId
        << " ORDER BY is_default DESC, id ASC";

    Json::Value rows = db->query(sql.str());

    result["code"] = 200;
    result["data"] = rows;
    return result;
}

Json::Value AddressService::addAddress(int64_t userId, const Json::Value& data) {
    Json::Value result;

    std::string contact = data.get("contact", "").asString();
    std::string phone = data.get("phone", "").asString();
    std::string detail = data.get("detail", "").asString();
    int isDefault = data.get("isDefault", 0).asInt();

    if (contact.empty() || phone.empty() || detail.empty()) {
        result["code"] = 400;
        result["msg"] = "地址信息不完整";
        return result;
    }

    if (isDefault == 1) {
        std::stringstream resetSql;
        resetSql << "UPDATE address SET is_default = 0 WHERE user_id = " << userId;
        db->execute(resetSql.str());
    }

    std::stringstream insertSql;
    insertSql << "INSERT INTO address (user_id, contact, phone, detail, is_default) VALUES ("
              << userId << ", '"
              << escapeSql(contact) << "', '"
              << escapeSql(phone) << "', '"
              << escapeSql(detail) << "', "
              << isDefault << ")";

    bool ok = db->execute(insertSql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "添加地址失败";
        return result;
    }

    result["code"] = 200;
    result["msg"] = "地址添加成功";
    return result;
}

Json::Value AddressService::updateAddress(int64_t userId, int64_t addressId,
                                           const Json::Value& data) {
    Json::Value result;

    std::stringstream checkSql;
    checkSql << "SELECT id FROM address WHERE id = " << addressId
             << " AND user_id = " << userId;
    Json::Value checkRows = db->query(checkSql.str());
    if (!checkRows.isArray() || checkRows.size() == 0) {
        result["code"] = 404;
        result["msg"] = "地址不存在";
        return result;
    }

    std::string contact = data.get("contact", "").asString();
    std::string phone = data.get("phone", "").asString();
    std::string detail = data.get("detail", "").asString();
    int isDefault = data.get("isDefault", 0).asInt();

    if (isDefault == 1) {
        std::stringstream resetSql;
        resetSql << "UPDATE address SET is_default = 0 WHERE user_id = " << userId;
        db->execute(resetSql.str());
    }

    std::stringstream updateSql;
    updateSql << "UPDATE address SET "
              << "contact = '" << escapeSql(contact) << "', "
              << "phone = '" << escapeSql(phone) << "', "
              << "detail = '" << escapeSql(detail) << "', "
              << "is_default = " << isDefault
              << " WHERE id = " << addressId << " AND user_id = " << userId;

    bool ok = db->execute(updateSql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "更新地址失败";
        return result;
    }

    result["code"] = 200;
    result["msg"] = "地址更新成功";
    return result;
}

Json::Value AddressService::deleteAddress(int64_t userId, int64_t addressId) {
    Json::Value result;

    std::stringstream checkSql;
    checkSql << "SELECT id FROM address WHERE id = " << addressId
             << " AND user_id = " << userId;
    Json::Value checkRows = db->query(checkSql.str());
    if (!checkRows.isArray() || checkRows.size() == 0) {
        result["code"] = 404;
        result["msg"] = "地址不存在";
        return result;
    }

    std::stringstream deleteSql;
    deleteSql << "DELETE FROM address WHERE id = " << addressId
              << " AND user_id = " << userId;

    bool ok = db->execute(deleteSql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "删除地址失败";
        return result;
    }

    result["code"] = 200;
    result["msg"] = "地址删除成功";
    return result;
}

} // namespace TakeAwayPlatform
