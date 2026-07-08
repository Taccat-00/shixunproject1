#include "order_service.h"
#include "order_utils.h"
#include <sstream>

namespace TakeAwayPlatform {

std::string OrderService::escapeSql(const std::string& input) {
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

Json::Value OrderService::createOrder(int64_t userId, const Json::Value& requestData) {
    Json::Value result;

    // 解析请求数据
    int64_t addressId = requestData.get("addressId", 0).asInt64();
    int64_t merchantId = requestData.get("merchantId", 0).asInt64();
    const Json::Value& items = requestData["items"];

    if (addressId <= 0 || merchantId <= 0 || !items.isArray() || items.size() == 0) {
        result["code"] = 400;
        result["msg"] = "订单数据不完整";
        return result;
    }

    // 1. 验证每个产品存在且库存充足
    int totalPrice = 0;
    for (const auto& item : items) {
        int64_t productId = item["productId"].asInt64();
        int quantity = item["quantity"].asInt();

        std::stringstream productSql;
        productSql << "SELECT id, price, stock, status FROM product WHERE id = "
                   << productId;
        Json::Value productRows = db->query(productSql.str());

        if (!productRows.isArray() || productRows.size() == 0) {
            result["code"] = 400;
            result["msg"] = "产品不存在: ID=" + std::to_string(productId);
            return result;
        }

        Json::Value product = productRows[0];
        int price = product["price"].asInt();
        int stock = product["stock"].asInt();
        int prodStatus = product["status"].asInt();

        if (prodStatus != 1) {
            result["code"] = 400;
            result["msg"] = "产品已下架: " + std::to_string(productId);
            return result;
        }

        if (stock < quantity) {
            std::stringstream msg;
            msg << "库存不足: 需要 " << quantity
                << ", 当前库存 " << stock;
            result["code"] = 400;
            result["msg"] = msg.str();
            return result;
        }

        totalPrice += price * quantity;
    }

    // 2. 生成订单号
    int64_t orderId = OrderUtils::generateOrderId(userId);

    // 开启事务
    db->execute("START TRANSACTION");

    try {
        // 3. 插入订单
        std::stringstream orderSql;
        orderSql << "INSERT INTO orders (id, user_id, merchant_id, address_id, total_price, status) VALUES ("
                 << orderId << ", "
                 << userId << ", "
                 << merchantId << ", "
                 << addressId << ", "
                 << totalPrice << ", 0)";
        if (!db->execute(orderSql.str())) {
            db->execute("ROLLBACK");
            result["code"] = 500;
            result["msg"] = "创建订单失败";
            return result;
        }

        // 4. 插入订单项并扣减库存
        for (const auto& item : items) {
            int64_t productId = item["productId"].asInt64();
            int quantity = item["quantity"].asInt();

            // 查询当前价格
            std::stringstream priceSql;
            priceSql << "SELECT price FROM product WHERE id = " << productId;
            Json::Value priceRows = db->query(priceSql.str());
            int price = priceRows[0]["price"].asInt();

            // 插入 order_item
            std::stringstream itemSql;
            itemSql << "INSERT INTO order_item (order_id, product_id, quantity, price) VALUES ("
                    << orderId << ", " << productId << ", " << quantity << ", " << price << ")";
            if (!db->execute(itemSql.str())) {
                db->execute("ROLLBACK");
                result["code"] = 500;
                result["msg"] = "创建订单项失败";
                return result;
            }

            // 扣减库存（防超卖：WHERE stock >= quantity）
            std::stringstream stockSql;
            stockSql << "UPDATE product SET stock = stock - " << quantity
                     << " WHERE id = " << productId << " AND stock >= " << quantity;
            if (!db->execute(stockSql.str())) {
                db->execute("ROLLBACK");
                result["code"] = 500;
                result["msg"] = "扣减库存失败";
                return result;
            }
        }

        db->execute("COMMIT");
    } catch (const std::exception& e) {
        db->execute("ROLLBACK");
        result["code"] = 500;
        result["msg"] = "订单创建异常";
        return result;
    }

    Json::Value data;
    data["orderId"] = orderId;
    data["totalPrice"] = totalPrice;

    result["code"] = 200;
    result["data"] = data;
    result["msg"] = "下单成功";
    return result;
}

Json::Value OrderService::mockPay(int64_t userId, int64_t orderId) {
    Json::Value result;

    // 查询订单
    std::stringstream checkSql;
    checkSql << "SELECT id, user_id, status FROM orders WHERE id = " << orderId;
    Json::Value rows = db->query(checkSql.str());
    if (!rows.isArray() || rows.size() == 0) {
        result["code"] = 404;
        result["msg"] = "订单不存在";
        return result;
    }

    Json::Value order = rows[0];
    int64_t orderUserId = order["user_id"].asInt64();
    int status = order["status"].asInt();

    if (orderUserId != userId) {
        result["code"] = 403;
        result["msg"] = "无权操作该订单";
        return result;
    }

    if (status != 0) {
        result["code"] = 400;
        result["msg"] = "订单状态不允许支付";
        return result;
    }

    // 更新为已支付 status=1
    std::stringstream updateSql;
    updateSql << "UPDATE orders SET status = 1 WHERE id = " << orderId;
    bool ok = db->execute(updateSql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "支付失败";
        return result;
    }

    result["code"] = 200;
    result["msg"] = "支付成功";
    return result;
}

Json::Value OrderService::getOrderList(int64_t userId, int role, int status,
                                        int page, int pageSize) {
    Json::Value result;

    int offset = (page - 1) * pageSize;
    if (offset < 0) offset = 0;

    std::stringstream condition;
    if (role == 0) {
        condition << " WHERE o.user_id = " << userId;
    } else if (role == 1) {
        condition << " WHERE o.merchant_id = " << userId;
    }
    // role == 2 (admin) 无限制

    if (status >= 0) {
        condition << (condition.str().empty() ? " WHERE" : " AND")
                  << " o.status = " << status;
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
            << "m.shop_name AS merchant_name, o.address_id, o.total_price, "
            << "o.status, o.cancel_reason, o.create_time "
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

Json::Value OrderService::getOrderDetail(int64_t orderId) {
    Json::Value result;

    // 查询订单基本信息
    std::stringstream orderSql;
    orderSql << "SELECT o.id, o.user_id, u.username, o.merchant_id, "
             << "m.shop_name AS merchant_name, o.address_id, o.total_price, "
             << "o.status, o.cancel_reason, o.create_time "
             << "FROM orders o "
             << "LEFT JOIN user u ON o.user_id = u.id "
             << "LEFT JOIN merchant m ON o.merchant_id = m.id "
             << "WHERE o.id = " << orderId;

    Json::Value orderRows = db->query(orderSql.str());
    if (!orderRows.isArray() || orderRows.size() == 0) {
        result["code"] = 404;
        result["msg"] = "订单不存在";
        return result;
    }

    Json::Value order = orderRows[0];

    // 查询订单项
    std::stringstream itemSql;
    itemSql << "SELECT oi.id, oi.product_id, p.name AS product_name, "
            << "oi.quantity, oi.price "
            << "FROM order_item oi "
            << "LEFT JOIN product p ON oi.product_id = p.id "
            << "WHERE oi.order_id = " << orderId;
    Json::Value items = db->query(itemSql.str());

    order["items"] = items;

    result["code"] = 200;
    result["data"] = order;
    return result;
}

} // namespace TakeAwayPlatform
