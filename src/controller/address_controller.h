#pragma once
#include <httplib.h>
#include "db_handler.h"

namespace TakeAwayPlatform {

class AddressController {
public:
    explicit AddressController(DatabaseHandler* db) : db(db) {}

    void handleGetList(const httplib::Request& req, httplib::Response& res);
    void handleAdd(const httplib::Request& req, httplib::Response& res);
    void handleUpdate(const httplib::Request& req, httplib::Response& res);
    void handleDelete(const httplib::Request& req, httplib::Response& res);

private:
    DatabaseHandler* db;
};

}
