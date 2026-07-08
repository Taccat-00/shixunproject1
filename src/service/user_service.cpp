#include "user_service.h"
#include "crypto_utils.h"
#include "jwt_utils.h"
#include "auth_middleware.h"
#include <sstream>

namespace TakeAwayPlatform {

std::string UserService::escapeSql(const std::string& input) {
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

std::string UserService::maskPhone(const std::string& phone) {
    if (phone.length() < 7) return phone;
    return phone.substr(0, 3) + "****" + phone.substr(phone.length() - 4);
}

Json::Value UserService::registerUser(const std::string& username,
                                       const std::string& password,
                                       const std::string& phone, int role) {
    Json::Value result;

    // 检查用户名是否已存在
    std::string checkSql = "SELECT id FROM user WHERE username = '"
                         + escapeSql(username) + "'";
    Json::Value existing = db->query(checkSql);
    if (existing.isArray() && existing.size() > 0) {
        result["code"] = 400;
        result["msg"] = "用户名已存在";
        return result;
    }

    // 密码哈希
    std::string hash = CryptoUtils::hashPassword(password);

    // 插入用户
    std::string escapedPhone = escapeSql(phone);
    std::string escapedHash = escapeSql(hash);
    std::stringstream insertSql;
    insertSql << "INSERT INTO user (username, password_hash, phone, role) VALUES ('"
              << escapeSql(username) << "', '"
              << escapedHash << "', '"
              << escapedPhone << "', "
              << role << ")";

    bool ok = db->execute(insertSql.str());
    if (!ok) {
        result["code"] = 500;
        result["msg"] = "注册失败，请稍后重试";
        return result;
    }

    result["code"] = 200;
    result["msg"] = "注册成功";
    return result;
}

Json::Value UserService::login(const std::string& username, const std::string& password) {
    Json::Value result;

    std::string sql = "SELECT id, username, password_hash, phone, role, status "
                      "FROM user WHERE username = '"
                    + escapeSql(username) + "'";
    Json::Value rows = db->query(sql);
    if (!rows.isArray() || rows.size() == 0) {
        result["code"] = 400;
        result["msg"] = "用户名或密码错误";
        return result;
    }

    Json::Value user = rows[0];

    // 检查账号状态
    int status = user["status"].asInt();
    if (status == 2 || status == 0) {
        result["code"] = 403;
        result["msg"] = "账号已被冻结或未激活";
        return result;
    }

    // 验证密码
    std::string storedHash = user["password_hash"].asString();
    if (!CryptoUtils::verifyPassword(password, storedHash)) {
        result["code"] = 400;
        result["msg"] = "用户名或密码错误";
        return result;
    }

    // 生成 JWT Token
    int64_t userId = user["id"].asInt64();
    int role = user["role"].asInt();
    std::string token = JwtUtils::generateToken(userId, role, AuthMiddleware::JWT_SECRET);

    Json::Value data;
    data["token"] = token;
    data["userId"] = userId;
    data["username"] = user["username"].asString();
    data["role"] = role;

    result["code"] = 200;
    result["data"] = data;
    result["msg"] = "登录成功";
    return result;
}

Json::Value UserService::getUserInfo(int64_t userId) {
    Json::Value result;

    std::stringstream sql;
    sql << "SELECT id, username, phone, role, status, create_time "
        << "FROM user WHERE id = " << userId;
    Json::Value rows = db->query(sql.str());
    if (!rows.isArray() || rows.size() == 0) {
        result["code"] = 404;
        result["msg"] = "用户不存在";
        return result;
    }

    Json::Value user = rows[0];
    // 脱敏手机号
    user["phone"] = maskPhone(user["phone"].asString());

    result["code"] = 200;
    result["data"] = user;
    return result;
}

Json::Value UserService::getAllUsers(int page, int pageSize, const std::string& keyword) {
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

    // 脱敏手机号
    for (auto& u : rows) {
        u["phone"] = maskPhone(u["phone"].asString());
    }

    Json::Value data;
    data["list"] = rows;
    data["total"] = total;
    data["page"] = page;
    data["pageSize"] = pageSize;

    result["code"] = 200;
    result["data"] = data;
    return result;
}

Json::Value UserService::freezeUser(int64_t userId, int status) {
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

} // namespace TakeAwayPlatform
