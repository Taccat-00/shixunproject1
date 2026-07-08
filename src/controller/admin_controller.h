#pragma once
#include <httplib.h>
#include "db_handler.h"

namespace TakeAwayPlatform {

class AdminController {
public:
    explicit AdminController(DatabaseHandler* db) : db(db) {}

    // 商家管理
    void handleApproveMerchant(const httplib::Request& req, httplib::Response& res);
    void handleGetMerchantList(const httplib::Request& req, httplib::Response& res);
    void handleCloseMerchant(const httplib::Request& req, httplib::Response& res);

    // 用户管理
    void handleGetUserList(const httplib::Request& req, httplib::Response& res);
    void handleFreezeUser(const httplib::Request& req, httplib::Response& res);

    // 订单管理
    void handleGetOrderList(const httplib::Request& req, httplib::Response& res);
    void handleForceCancelOrder(const httplib::Request& req, httplib::Response& res);

    // 菜品管理
    void handleForceDownProduct(const httplib::Request& req, httplib::Response& res);

    // 分类管理
    void handleGetCategoryList(const httplib::Request& req, httplib::Response& res);
    void handleAddCategory(const httplib::Request& req, httplib::Response& res);
    void handleUpdateCategory(const httplib::Request& req, httplib::Response& res);
    void handleDeleteCategory(const httplib::Request& req, httplib::Response& res);

    // 系统配置
    void handleGetConfigList(const httplib::Request& req, httplib::Response& res);
    void handleUpdateConfig(const httplib::Request& req, httplib::Response& res);

    // 审计日志
    void handleGetLogList(const httplib::Request& req, httplib::Response& res);

private:
    DatabaseHandler* db;
};

}
