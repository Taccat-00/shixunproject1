#pragma once
#include <string>

namespace TakeAwayPlatform {

class CryptoUtils {
public:
    static std::string hashPassword(const std::string& password);
    static bool verifyPassword(const std::string& password, const std::string& hash);

private:
    static std::string generateSalt(int length = 16);
    static std::string sha256(const std::string& data);
};

}
