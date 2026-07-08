#include "jwt_utils.h"
#include <openssl/hmac.h>
#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/buffer.h>
#include <ctime>
#include <sstream>
#include <vector>

namespace TakeAwayPlatform {

std::string JwtUtils::base64UrlEncode(const std::string& data) {
    BIO* b64 = BIO_new(BIO_f_base64());
    BIO* mem = BIO_new(BIO_s_mem());
    b64 = BIO_push(b64, mem);
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
    BIO_write(b64, data.c_str(), static_cast<int>(data.size()));
    BIO_flush(b64);

    BUF_MEM* bufMem = nullptr;
    BIO_get_mem_ptr(b64, &bufMem);
    std::string encoded(bufMem->data, bufMem->length);
    BIO_free_all(b64);

    for (char& c : encoded) {
        if (c == '+') c = '-';
        else if (c == '/') c = '_';
    }

    while (!encoded.empty() && encoded.back() == '=') {
        encoded.pop_back();
    }

    return encoded;
}

std::string JwtUtils::base64UrlDecode(const std::string& data) {
    std::string padded = data;
    for (char& c : padded) {
        if (c == '-') c = '+';
        else if (c == '_') c = '/';
    }

    int pad = (4 - (static_cast<int>(padded.size()) % 4)) % 4;
    padded.append(pad, '=');

    BIO* b64 = BIO_new(BIO_f_base64());
    BIO* mem = BIO_new(BIO_s_mem());
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
    BIO_write(mem, padded.c_str(), static_cast<int>(padded.size()));
    b64 = BIO_push(b64, mem);

    std::vector<char> buffer(padded.size());
    int len = BIO_read(b64, buffer.data(), static_cast<int>(padded.size()));
    BIO_free_all(b64);

    if (len <= 0) return "";
    return std::string(buffer.data(), len);
}

std::string JwtUtils::hmacSha256(const std::string& data, const std::string& key) {
    unsigned char result[EVP_MAX_MD_SIZE];
    unsigned int resultLen = 0;

    HMAC(EVP_sha256(),
         key.c_str(), static_cast<int>(key.size()),
         reinterpret_cast<const unsigned char*>(data.c_str()), data.size(),
         result, &resultLen);

    return std::string(reinterpret_cast<char*>(result), resultLen);
}

std::string JwtUtils::jsonToString(const Json::Value& json) {
    Json::StreamWriterBuilder builder;
    builder["indentation"] = "";
    builder["emitUTF8"] = true;
    return Json::writeString(builder, json);
}

std::string JwtUtils::generateToken(int64_t userId, int role, const std::string& secret, int expireSeconds) {
    Json::Value header;
    header["alg"] = "HS256";
    header["typ"] = "JWT";

    int64_t now = static_cast<int64_t>(std::time(nullptr));
    Json::Value payload;
    payload["userId"] = userId;
    payload["role"] = role;
    payload["iat"] = now;
    payload["exp"] = now + expireSeconds;

    std::string headerEncoded = base64UrlEncode(jsonToString(header));
    std::string payloadEncoded = base64UrlEncode(jsonToString(payload));

    std::string message = headerEncoded + "." + payloadEncoded;
    std::string signature = base64UrlEncode(hmacSha256(message, secret));

    return message + "." + signature;
}

Json::Value JwtUtils::verifyToken(const std::string& token, const std::string& secret) {
    Json::Value result;

    size_t firstDot = token.find('.');
    size_t secondDot = token.find('.', firstDot + 1);

    if (firstDot == std::string::npos || secondDot == std::string::npos) {
        result["valid"] = false;
        result["error"] = "Invalid token format";
        return result;
    }

    std::string headerEncoded = token.substr(0, firstDot);
    std::string payloadEncoded = token.substr(firstDot + 1, secondDot - firstDot - 1);
    std::string signatureEncoded = token.substr(secondDot + 1);

    std::string message = headerEncoded + "." + payloadEncoded;
    std::string expectedSignature = base64UrlEncode(hmacSha256(message, secret));

    if (expectedSignature != signatureEncoded) {
        result["valid"] = false;
        result["error"] = "Invalid signature";
        return result;
    }

    std::string payloadJson = base64UrlDecode(payloadEncoded);
    Json::Value payload;
    Json::CharReaderBuilder readerBuilder;
    std::string errors;
    std::istringstream iss(payloadJson);

    if (!Json::parseFromStream(readerBuilder, iss, &payload, &errors)) {
        result["valid"] = false;
        result["error"] = "Failed to parse payload";
        return result;
    }

    int64_t exp = payload.get("exp", 0).asInt64();
    int64_t now = static_cast<int64_t>(std::time(nullptr));

    if (now > exp) {
        result["valid"] = false;
        result["error"] = "Token expired";
        return result;
    }

    result["valid"] = true;
    result["userId"] = payload["userId"];
    result["role"] = payload["role"];
    return result;
}

}
