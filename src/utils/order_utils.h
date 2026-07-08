#pragma once
#include <string>
#include <cstdint>

namespace TakeAwayPlatform {

class OrderUtils {
public:
    static int64_t generateOrderId(int64_t userId);

private:
    static int64_t getTimestampMillis();
    static int getRandomDigits(int count);
};

}
