#include "crypto_utils.h"
#include <openssl/rand.h>
#include <openssl/sha.h>
#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/buffer.h>
#include <sstream>
#include <iomanip>
#include <vector>

namespace TakeAwayPlatform {

std::string CryptoUtils::generateSalt(int length) {
    std::vector<unsigned char> salt(length);
    RAND_bytes(salt.data(), length);

    BIO* b64 = BIO_new(BIO_f_base64());
    BIO* mem = BIO_new(BIO_s_mem());
    b64 = BIO_push(b64, mem);
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
    BIO_write(b64, salt.data(), length);
    BIO_flush(b64);

    BUF_MEM* bufMem = nullptr;
    BIO_get_mem_ptr(b64, &bufMem);
    std::string encoded(bufMem->data, bufMem->length);
    BIO_free_all(b64);

    while (!encoded.empty() && encoded.back() == '=') {
        encoded.pop_back();
    }

    return encoded;
}

std::string CryptoUtils::sha256(const std::string& data) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(data.c_str()), data.size(), hash);

    std::ostringstream oss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
        oss << std::hex << std::setfill('0') << std::setw(2) << static_cast<int>(hash[i]);
    }
    return oss.str();
}

std::string CryptoUtils::hashPassword(const std::string& password) {
    std::string salt = generateSalt(16);
    std::string hash = sha256(salt + password);
    return "$2b$12$" + salt + "$" + hash;
}

bool CryptoUtils::verifyPassword(const std::string& password, const std::string& storedHash) {
    if (storedHash.find("$2b$12$") != 0) {
        return false;
    }

    std::string remainder = storedHash.substr(7);
    size_t dollarPos = remainder.find('$');
    if (dollarPos == std::string::npos) {
        return false;
    }

    std::string salt = remainder.substr(0, dollarPos);
    std::string hashPart = remainder.substr(dollarPos + 1);

    std::string computedHash = sha256(salt + password);
    return computedHash == hashPart;
}

}
