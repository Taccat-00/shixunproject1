#include "merchant_service.h"
#include <sstream>

namespace TakeAwayPlatform {

std::string MerchantService::escapeSql(const std::string& input) {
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

Json::Value MerchantService::acceptOrder(int64_t merchantId, int64_t orderId) {
    Json::Value result;

    // 查询订单
    std::stringstream checkSql;
    checkSql << "SELECT id, merchant_id, status FROM orders WHERE id = " << orderId;
    Json::Value rows = db->query(checkSql.str());
    if (!rows.isArray() || rows.size() == 0) {
        result["code"] = 404;
        result["msg"] = "订单不存在";
        return result;
    }

    Json::Value order = rows[0];
    int64_t orderMerchantId = order["merchant_id"].asInt64();
    int status = order["status"].asInt();

    if (orderMerchantId != merchantId) {
        result["code"] = 403;
        result["msg"] = "无权操作该订单";
        return result;
    }

    if (status != 1) {
        result["code"] = 400;
        result["msg"] = "当前订单状态不允许接单";
        return result;
    }

    // 更新状态: status=2 表示已接单/配送中
    std::stringstream updateSql;
    updateSql << "UPDATE orders SET status = 2 WHERE id = " << orderId;

    bool ok = db->execute(updateSql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "接单失败";
        return result;
    }

    result["code"] = 200;
    result["msg"] = "接单成功";
    return result;
}

Json::Value MerchantService::rejectOrder(int64_t merchantId, int64_t orderId,
                                          const std::string& reason) {
    Json::Value result;

    // 查询订单
    std::stringstream checkSql;
    checkSql << "SELECT id, merchant_id, status FROM orders WHERE id = " << orderId;
    Json::Value rows = db->query(checkSql.str());
    if (!rows.isArray() || rows.size() == 0) {
        result["code"] = 404;
        result["msg"] = "订单不存在";
        return result;
    }

    Json::Value order = rows[0];
    int64_t orderMerchantId = order["merchant_id"].asInt64();
    int status = order["status"].asInt();

    if (orderMerchantId != merchantId) {
        result["code"] = 403;
        result["msg"] = "无权操作该订单";
        return result;
    }

    if (status != 1) {
        result["code"] = 400;
        result["msg"] = "当前订单状态不允许拒绝";
        return result;
    }

    // 恢复库存：遍历 order_item
    std::stringstream itemSql;
    itemSql << "SELECT product_id, quantity FROM order_item WHERE order_id = " << orderId;
    Json::Value items = db->query(itemSql.str());
    for (const auto& item : items) {
        int64_t productId = item["product_id"].asInt64();
        int quantity = item["quantity"].asInt();
        std::stringstream restoreSql;
        restoreSql << "UPDATE product SET stock = stock + " << quantity
                   << " WHERE id = " << productId;
        db->execute(restoreSql.str());
    }

    // 更新订单状态: status=4 表示已取消
    std::stringstream updateSql;
    updateSql << "UPDATE orders SET status = 4, cancel_reason = '"
              << escapeSql(reason) << "' WHERE id = " << orderId;

    bool ok = db->execute(updateSql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "拒单失败";
        return result;
    }

    result["code"] = 200;
    result["msg"] = "已拒绝订单";
    return result;
}

Json::Value MerchantService::getOrderList(int64_t merchantId, int status,
                                           int page, int pageSize) {
    Json::Value result;

    int offset = (page - 1) * pageSize;
    if (offset < 0) offset = 0;

    std::stringstream condition;
    condition << " WHERE o.merchant_id = " << merchantId;
    if (status >= 0) {
        condition << " AND o.status = " << status;
    }

    // 总数
    std::stringstream countSql;
    countSql << "SELECT COUNT(*) AS total FROM orders o" << condition.str();
    Json::Value countRows = db->query(countSql.str());
    int total = 0;
    if (countRows.isArray() && countRows.size() > 0) {
        total = countRows[0]["total"].asInt();
    }

    // 列表
    std::stringstream listSql;
    listSql << "SELECT o.id, o.user_id, u.username, o.merchant_id, "
            << "o.address_id, o.total_price, o.status, o.cancel_reason, o.create_time "
            << "FROM orders o "
            << "LEFT JOIN user u ON o.user_id = u.id"
            << condition.str()
            << " ORDER BY o.id DESC LIMIT " << pageSize << " OFFSET " << offset;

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

Json::Value MerchantService::updateProduct(int64_t merchantId, int64_t productId,
                                            const Json::Value& data) {
    Json::Value result;

    // 验证产品属于该商家
    std::stringstream checkSql;
    checkSql << "SELECT id FROM product WHERE id = " << productId
             << " AND merchant_id = " << merchantId;
    Json::Value checkRows = db->query(checkSql.str());
    if (!checkRows.isArray() || checkRows.size() == 0) {
        result["code"] = 404;
        result["msg"] = "菜品不存在或无权操作";
        return result;
    }

    std::string name = data.get("name", "").asString();
    int categoryId = data.get("categoryId", 0).asInt();
    int price = data.get("price", 0).asInt();
    int stock = data.get("stock", 0).asInt();
    int status = data.get("status", 1).asInt();

    std::stringstream updateSql;
    updateSql << "UPDATE product SET ";
    if (!name.empty()) {
        updateSql << "name = '" << escapeSql(name) << "', ";
    }
    if (categoryId > 0) {
        updateSql << "category_id = " << categoryId << ", ";
    }
    updateSql << "price = " << price << ", "
              << "stock = " << stock << ", "
              << "status = " << status
              << " WHERE id = " << productId;

    bool ok = db->execute(updateSql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "更新菜品失败";
        return result;
    }

    result["code"] = 200;
    result["msg"] = "菜品更新成功";
    return result;
}

Json::Value MerchantService::addProduct(int64_t merchantId, const Json::Value& data) {
    Json::Value result;

    std::string name = data.get("name", "").asString();
    int categoryId = data.get("categoryId", 0).asInt();
    int price = data.get("price", 0).asInt();
    int stock = data.get("stock", 0).asInt();

    if (name.empty() || categoryId <= 0 || price <= 0) {
        result["code"] = 400;
        result["msg"] = "菜品信息不完整";
        return result;
    }

    std::stringstream insertSql;
    insertSql << "INSERT INTO product (merchant_id, category_id, name, price, stock) VALUES ("
              << merchantId << ", "
              << categoryId << ", '"
              << escapeSql(name) << "', "
              << price << ", "
              << stock << ")";

    bool ok = db->execute(insertSql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "添加菜品失败";
        return result;
    }

    result["code"] = 200;
    result["msg"] = "菜品添加成功";
    return result;
}

Json::Value MerchantService::getProductList(int64_t merchantId, int page, int pageSize) {
    Json::Value result;

    int offset = (page - 1) * pageSize;
    if (offset < 0) offset = 0;

    std::stringstream countSql;
    countSql << "SELECT COUNT(*) AS total FROM product WHERE merchant_id = " << merchantId;
    Json::Value countRows = db->query(countSql.str());
    int total = 0;
    if (countRows.isArray() && countRows.size() > 0) {
        total = countRows[0]["total"].asInt();
    }

    std::stringstream listSql;
    listSql << "SELECT p.id, p.category_id, c.name AS category_name, "
            << "p.name, p.price, p.stock, p.status, p.create_time "
            << "FROM product p "
            << "LEFT JOIN category c ON p.category_id = c.id "
            << "WHERE p.merchant_id = " << merchantId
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

} // namespace TakeAwayPlatform
