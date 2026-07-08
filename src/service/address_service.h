#pragma once

#include "common.h"
#include "db_handler.h"

namespace TakeAwayPlatform {

class AddressService {
public:
    explicit AddressService(DatabaseHandler* db) : db(db) {}

    Json::Value getAddressList(int64_t userId);
    Json::Value addAddress(int64_t userId, const Json::Value& data);
    Json::Value updateAddress(int64_t userId, int64_t addressId, const Json::Value& data);
    Json::Value deleteAddress(int64_t userId, int64_t addressId);

private:
    DatabaseHandler* db;

    std::string escapeSql(const std::string& input);
};

} // namespace TakeAwayPlatform
