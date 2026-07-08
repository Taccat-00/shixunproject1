#pragma once

#include "common.h"
#include "db_handler.h"
#include <memory>

namespace TakeAwayPlatform {

class AddressDAO {
public:
    explicit AddressDAO(std::unique_ptr<DatabaseHandler> db);

    Json::Value findByUser(int64_t userId);
    bool insert(int64_t userId, const std::string& contactName, const std::string& phone,
                const std::string& province, const std::string& city,
                const std::string& district, const std::string& detail, int isDefault);
    bool update(int64_t addressId, const std::string& contactName, const std::string& phone,
                const std::string& province, const std::string& city,
                const std::string& district, const std::string& detail, int isDefault);
    bool deleteById(int64_t addressId);
    bool setDefault(int64_t userId, int64_t addressId);

private:
    std::unique_ptr<DatabaseHandler> db;
};

} // namespace TakeAwayPlatform
