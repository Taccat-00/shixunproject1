#pragma once

#include "common.h"
#include "db_handler.h"

namespace TakeAwayPlatform {

class AdminService {
public:
    explicit AdminService(DatabaseHandler* db) : db(db) {}

    // 商家管理
    Json::Value approveMerchant(int64_t merchantId, int status, const std::string& reason);
    Json::Value getMerchantList(int page = 1, int pageSize = 20);
    Json::Value closeMerchant(int64_t merchantId);

    // 用户管理
    Json::Value getUserList(int page, int pageSize, const std::string& keyword);
    Json::Value freezeUser(int64_t userId, int status);

    // 订单管理
    Json::Value getOrderList(int status, int page, int pageSize);
    Json::Value forceCancelOrder(int64_t orderId, const std::string& reason, int64_t operatorId);

    // 菜品管理
    Json::Value forceDownProduct(int64_t productId, const std::string& reason);

    // 分类管理
    Json::Value getCategoryList();
    Json::Value addCategory(const std::string& name, int sort);
    Json::Value updateCategory(int id, const std::string& name, int sort);
    Json::Value deleteCategory(int id);

    // 系统配置
    Json::Value getConfigList();
    Json::Value updateConfig(const std::string& key, const std::string& value);

    // 日志
    Json::Value getLogList(int page = 1, int pageSize = 20);

private:
    DatabaseHandler* db;

    void writeAuditLog(int64_t operatorId, const std::string& module,
                       const std::string& action, const std::string& detail);
    std::string escapeSql(const std::string& input);
};

} // namespace TakeAwayPlatform
