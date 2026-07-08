#pragma once

#include "common.h"
#include "db_handler.h"
#include <memory>

namespace TakeAwayPlatform {

class CategoryDAO {
public:
    explicit CategoryDAO(std::unique_ptr<DatabaseHandler> db);

    Json::Value findAll();
    bool insert(const std::string& name, int sortOrder);
    bool update(int categoryId, const std::string& name, int sortOrder);
    bool deleteById(int categoryId);
    int countProductByCategory(int categoryId);

private:
    std::unique_ptr<DatabaseHandler> db;
};

} // namespace TakeAwayPlatform
