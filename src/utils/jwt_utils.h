#pragma once
#include <string>
#include <json/json.h>

namespace TakeAwayPlatform {

class JwtUtils {
public:
    static std::string generateToken(int64_t userId, int role, const std::string& secret, int expireSeconds = 86400);
    static Json::Value verifyToken(const std::string& token, const std::string& secret);

private:
    static std::string base64UrlEncode(const std::string& data);
    static std::string base64UrlDecode(const std::string& data);
    static std::string hmacSha256(const std::string& data, const std::string& key);
    static std::string jsonToString(const Json::Value& json);
};

}
