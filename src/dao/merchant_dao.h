#pragma once

#include "common.h"
#include "db_handler.h"
#include <memory>

namespace TakeAwayPlatform {

class MerchantDAO {
public:
    explicit MerchantDAO(std::unique_ptr<DatabaseHandler> db);

    Json::Value findById(int64_t merchantId);
    Json::Value findByUserId(int64_t userId);
    bool insert(int64_t userId, const std::string& shopName);
    bool updateStatus(int64_t merchantId, int status);
    Json::Value findAll(int page, int pageSize);

private:
    std::unique_ptr<DatabaseHandler> db;
};

} // namespace TakeAwayPlatform
