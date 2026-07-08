#include "order_utils.h"
#include <chrono>
#include <random>

namespace TakeAwayPlatform {

int64_t OrderUtils::getTimestampMillis() {
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
    return ms.count();
}

int OrderUtils::getRandomDigits(int count) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    int min = 1;
    for (int i = 1; i < count; ++i) min *= 10;
    int max = min * 10 - 1;
    std::uniform_int_distribution<> dis(min, max);
    return dis(gen);
}

int64_t OrderUtils::generateOrderId(int64_t userId) {
    int64_t timestamp = getTimestampMillis();
    int randomPart = getRandomDigits(4);
    int64_t userIdSuffix = userId % 10000;

    return timestamp * 100000000LL + static_cast<int64_t>(randomPart) * 10000 + userIdSuffix;
}

}
