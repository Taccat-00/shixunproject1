#include "admin_service.h"
#include <sstream>

namespace TakeAwayPlatform {

std::string AdminService::escapeSql(const std::string& input) {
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

void AdminService::writeAuditLog(int64_t operatorId, const std::string& module,
                                  const std::string& action, const std::string& detail) {
    std::stringstream sql;
    sql << "INSERT INTO audit_log (operator_id, module, action, detail) VALUES ("
        << operatorId << ", '"
        << escapeSql(module) << "', '"
        << escapeSql(action) << "', '"
        << escapeSql(detail) << "')";
    db->execute(sql.str());
}

// ======================== 商家管理 ========================

Json::Value AdminService::approveMerchant(int64_t merchantId, int status,
                                           const std::string& reason) {
    Json::Value result;

    std::stringstream checkSql;
    checkSql << "SELECT id FROM merchant WHERE id = " << merchantId;
    Json::Value rows = db->query(checkSql.str());
    if (!rows.isArray() || rows.size() == 0) {
        result["code"] = 404;
        result["msg"] = "商家不存在";
        return result;
    }

    std::stringstream updateSql;
    updateSql << "UPDATE merchant SET status = " << status
              << " WHERE id = " << merchantId;
    bool ok = db->execute(updateSql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "操作失败";
        return result;
    }

    result["code"] = 200;
    result["msg"] = (status == 1) ? "商家审核通过" : "商家审核拒绝";
    return result;
}

Json::Value AdminService::getMerchantList(int page, int pageSize) {
    Json::Value result;

    int offset = (page - 1) * pageSize;
    if (offset < 0) offset = 0;

    Json::Value countRows = db->query("SELECT COUNT(*) AS total FROM merchant");
    int total = 0;
    if (countRows.isArray() && countRows.size() > 0) {
        total = countRows[0]["total"].asInt();
    }

    std::stringstream listSql;
    listSql << "SELECT m.id, m.user_id, u.username, m.shop_name, m.status, m.create_time "
            << "FROM merchant m "
            << "LEFT JOIN user u ON m.user_id = u.id "
            << "ORDER BY m.id DESC LIMIT " << pageSize << " OFFSET " << offset;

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

Json::Value AdminService::closeMerchant(int64_t merchantId) {
    Json::Value result;

    // 关闭商家
    std::stringstream merchantSql;
    merchantSql << "UPDATE merchant SET status = 2 WHERE id = " << merchantId;
    db->execute(merchantSql.str());

    // 同时下架该商家的所有菜品
    std::stringstream productSql;
    productSql << "UPDATE product SET status = 0 WHERE merchant_id = " << merchantId;
    db->execute(productSql.str());

    result["code"] = 200;
    result["msg"] = "商家已关闭，所有菜品已下架";
    return result;
}

// ======================== 用户管理 ========================

Json::Value AdminService::getUserList(int page, int pageSize, const std::string& keyword) {
    Json::Value result;

    int offset = (page - 1) * pageSize;
    if (offset < 0) offset = 0;

    std::stringstream countSql;
    countSql << "SELECT COUNT(*) AS total FROM user";
    if (!keyword.empty()) {
        countSql << " WHERE username LIKE '%" << escapeSql(keyword) << "%'"
                 << " OR phone LIKE '%" << escapeSql(keyword) << "%'";
    }
    Json::Value countRows = db->query(countSql.str());
    int total = 0;
    if (countRows.isArray() && countRows.size() > 0) {
        total = countRows[0]["total"].asInt();
    }

    std::stringstream listSql;
    listSql << "SELECT id, username, phone, role, status, create_time FROM user";
    if (!keyword.empty()) {
        listSql << " WHERE username LIKE '%" << escapeSql(keyword) << "%'"
                << " OR phone LIKE '%" << escapeSql(keyword) << "%'";
    }
    listSql << " ORDER BY id DESC LIMIT " << pageSize << " OFFSET " << offset;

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

Json::Value AdminService::freezeUser(int64_t userId, int status) {
    Json::Value result;

    std::stringstream sql;
    sql << "UPDATE user SET status = " << status << " WHERE id = " << userId;
    bool ok = db->execute(sql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "操作失败";
        return result;
    }

    result["code"] = 200;
    result["msg"] = (status == 2) ? "用户已冻结" : "用户已解冻";
    return result;
}

// ======================== 订单管理 ========================

Json::Value AdminService::getOrderList(int status, int page, int pageSize) {
    Json::Value result;

    int offset = (page - 1) * pageSize;
    if (offset < 0) offset = 0;

    std::stringstream condition;
    if (status >= 0) {
        condition << " WHERE o.status = " << status;
    }

    std::stringstream countSql;
    countSql << "SELECT COUNT(*) AS total FROM orders o" << condition.str();
    Json::Value countRows = db->query(countSql.str());
    int total = 0;
    if (countRows.isArray() && countRows.size() > 0) {
        total = countRows[0]["total"].asInt();
    }

    std::stringstream listSql;
    listSql << "SELECT o.id, o.user_id, u.username, o.merchant_id, "
            << "m.shop_name AS merchant_name, o.total_price, o.status, "
            << "o.cancel_reason, o.create_time "
            << "FROM orders o "
            << "LEFT JOIN user u ON o.user_id = u.id "
            << "LEFT JOIN merchant m ON o.merchant_id = m.id"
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

Json::Value AdminService::forceCancelOrder(int64_t orderId, const std::string& reason,
                                            int64_t operatorId) {
    Json::Value result;

    // 查询订单
    std::stringstream checkSql;
    checkSql << "SELECT id, status FROM orders WHERE id = " << orderId;
    Json::Value rows = db->query(checkSql.str());
    if (!rows.isArray() || rows.size() == 0) {
        result["code"] = 404;
        result["msg"] = "订单不存在";
        return result;
    }

    Json::Value order = rows[0];
    int status = order["status"].asInt();

    // status 3 是已完成，不可取消
    if (status == 3) {
        result["code"] = 400;
        result["msg"] = "已完成订单无法取消";
        return result;
    }

    // status 4 已取消，不可重复取消
    if (status == 4) {
        result["code"] = 400;
        result["msg"] = "订单已处于取消状态";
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

    // 模拟退款日志（模拟支付，无需真实退款逻辑）
    writeAuditLog(operatorId, "order", "refund",
                  "模拟退款: 订单 #" + std::to_string(orderId));

    // 更新订单状态为取消
    std::stringstream cancelSql;
    cancelSql << "UPDATE orders SET status = 4, cancel_reason = '"
              << escapeSql(reason) << "' WHERE id = " << orderId;
    bool ok = db->execute(cancelSql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "取消失败";
        return result;
    }

    // 记录审计日志
    writeAuditLog(operatorId, "order", "force_cancel_and_refund",
                  "取消订单 #" + std::to_string(orderId) + ": " + reason);

    result["code"] = 200;
    result["msg"] = "订单已强制取消";
    return result;
}

// ======================== 菜品管理 ========================

Json::Value AdminService::forceDownProduct(int64_t productId, const std::string& reason) {
    Json::Value result;

    std::stringstream sql;
    sql << "UPDATE product SET status = 0 WHERE id = " << productId;
    bool ok = db->execute(sql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "下架失败";
        return result;
    }

    result["code"] = 200;
    result["msg"] = "菜品已强制下架";
    return result;
}

// ======================== 分类管理 ========================

Json::Value AdminService::getCategoryList() {
    Json::Value result;

    Json::Value rows = db->query("SELECT id, name, sort FROM category ORDER BY sort ASC");

    result["code"] = 200;
    result["data"] = rows;
    return result;
}

Json::Value AdminService::addCategory(const std::string& name, int sort) {
    Json::Value result;

    if (name.empty()) {
        result["code"] = 400;
        result["msg"] = "分类名称不能为空";
        return result;
    }

    std::stringstream sql;
    sql << "INSERT INTO category (name, sort) VALUES ('"
        << escapeSql(name) << "', " << sort << ")";
    bool ok = db->execute(sql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "添加分类失败";
        return result;
    }

    result["code"] = 200;
    result["msg"] = "分类添加成功";
    return result;
}

Json::Value AdminService::updateCategory(int id, const std::string& name, int sort) {
    Json::Value result;

    std::stringstream sql;
    sql << "UPDATE category SET name = '" << escapeSql(name)
        << "', sort = " << sort << " WHERE id = " << id;
    bool ok = db->execute(sql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "更新分类失败";
        return result;
    }

    result["code"] = 200;
    result["msg"] = "分类更新成功";
    return result;
}

Json::Value AdminService::deleteCategory(int id) {
    Json::Value result;

    // 检查该分类下是否有菜品
    std::stringstream countSql;
    countSql << "SELECT COUNT(*) AS total FROM product WHERE category_id = " << id;
    Json::Value countRows = db->query(countSql.str());
    if (countRows.isArray() && countRows.size() > 0) {
        int total = countRows[0]["total"].asInt();
        if (total > 0) {
            result["code"] = 400;
            result["msg"] = "该分类下还有 " + std::to_string(total) + " 个菜品，无法删除";
            return result;
        }
    }

    std::stringstream sql;
    sql << "DELETE FROM category WHERE id = " << id;
    bool ok = db->execute(sql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "删除分类失败";
        return result;
    }

    result["code"] = 200;
    result["msg"] = "分类删除成功";
    return result;
}

// ======================== 系统配置 ========================

Json::Value AdminService::getConfigList() {
    Json::Value result;

    Json::Value rows = db->query("SELECT id, config_key, config_value FROM system_config");

    result["code"] = 200;
    result["data"] = rows;
    return result;
}

Json::Value AdminService::updateConfig(const std::string& key, const std::string& value) {
    Json::Value result;

    // 检查配置项是否存在
    std::stringstream checkSql;
    checkSql << "SELECT id FROM system_config WHERE config_key = '"
             << escapeSql(key) << "'";
    Json::Value checkRows = db->query(checkSql.str());

    if (checkRows.isArray() && checkRows.size() > 0) {
        // 更新
        std::stringstream updateSql;
        updateSql << "UPDATE system_config SET config_value = '"
                  << escapeSql(value) << "' WHERE config_key = '"
                  << escapeSql(key) << "'";
        db->execute(updateSql.str());
    } else {
        // 插入
        std::stringstream insertSql;
        insertSql << "INSERT INTO system_config (config_key, config_value) VALUES ('"
                  << escapeSql(key) << "', '" << escapeSql(value) << "')";
        db->execute(insertSql.str());
    }

    result["code"] = 200;
    result["msg"] = "配置已更新";
    return result;
}

// ======================== 日志 ========================

Json::Value AdminService::getLogList(int page, int pageSize) {
    Json::Value result;

    int offset = (page - 1) * pageSize;
    if (offset < 0) offset = 0;

    Json::Value countRows = db->query("SELECT COUNT(*) AS total FROM audit_log");
    int total = 0;
    if (countRows.isArray() && countRows.size() > 0) {
        total = countRows[0]["total"].asInt();
    }

    std::stringstream listSql;
    listSql << "SELECT id, operator_id, module, action, detail, create_time "
            << "FROM audit_log "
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

} // namespace TakeAwayPlatform
