#include "product_service.h"
#include <sstream>

namespace TakeAwayPlatform {

std::string ProductService::escapeSql(const std::string& input) {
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

Json::Value ProductService::getProductList(int64_t merchantId, int categoryId,
                                            int page, int pageSize) {
    Json::Value result;

    int offset = (page - 1) * pageSize;
    if (offset < 0) offset = 0;

    // 构建 WHERE 条件
    std::stringstream condition;
    bool hasCondition = false;
    if (merchantId > 0) {
        condition << " WHERE p.merchant_id = " << merchantId;
        hasCondition = true;
    }
    if (categoryId > 0) {
        condition << (hasCondition ? " AND" : " WHERE")
                  << " p.category_id = " << categoryId;
    }

    // 总数查询
    std::stringstream countSql;
    countSql << "SELECT COUNT(*) AS total FROM product p" << condition.str();
    Json::Value countRows = db->query(countSql.str());
    int total = 0;
    if (countRows.isArray() && countRows.size() > 0) {
        total = countRows[0]["total"].asInt();
    }

    // 列表查询（JOIN category 和 merchant）
    std::stringstream listSql;
    listSql << "SELECT p.id, p.merchant_id, m.shop_name AS merchant_name, "
            << "p.category_id, c.name AS category_name, "
            << "p.name, p.price, p.stock, p.status, p.create_time "
            << "FROM product p "
            << "LEFT JOIN category c ON p.category_id = c.id "
            << "LEFT JOIN merchant m ON p.merchant_id = m.id"
            << condition.str()
            << " ORDER BY p.id DESC LIMIT " << pageSize << " OFFSET " << offset;

    Json::Value rows = db->query(listSql.str());

    Json::Value data;
    data["list"] = rows;
    data["total"] = total;
    data["page"] = page;
    data["pageSize"] = pageSize;

    result["code"] = 200;
    result["data"] = data;
    return result;
}

Json::Value ProductService::getMerchantList(int page, int pageSize) {
    Json::Value result;

    int offset = (page - 1) * pageSize;
    if (offset < 0) offset = 0;

    // 总数
    Json::Value countRows = db->query(
        "SELECT COUNT(*) AS total FROM merchant WHERE status = 1");
    int total = 0;
    if (countRows.isArray() && countRows.size() > 0) {
        total = countRows[0]["total"].asInt();
    }

    // 列表
    std::stringstream listSql;
    listSql << "SELECT id, user_id, shop_name, status, create_time "
            << "FROM merchant WHERE status = 1 "
            << "ORDER BY id DESC LIMIT " << pageSize << " OFFSET " << offset;

    Json::Value rows = db->query(listSql.str());

    Json::Value data;
    data["list"] = rows;
    data["total"] = total;
    data["page"] = page;
    data["pageSize"] = pageSize;

    result["code"] = 200;
    result["data"] = data;
    return result;
}

Json::Value ProductService::getProductById(int64_t productId) {
    Json::Value result;

    std::stringstream sql;
    sql << "SELECT p.id, p.merchant_id, m.shop_name AS merchant_name, "
        << "p.category_id, c.name AS category_name, "
        << "p.name, p.price, p.stock, p.status, p.create_time "
        << "FROM product p "
        << "LEFT JOIN category c ON p.category_id = c.id "
        << "LEFT JOIN merchant m ON p.merchant_id = m.id "
        << "WHERE p.id = " << productId;

    Json::Value rows = db->query(sql.str());
    if (!rows.isArray() || rows.size() == 0) {
        result["code"] = 404;
        result["msg"] = "菜品不存在";
        return result;
    }

    result["code"] = 200;
    result["data"] = rows[0];
    return result;
}

} // namespace TakeAwayPlatform
