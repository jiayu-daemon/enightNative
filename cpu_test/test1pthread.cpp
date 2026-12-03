#include <chrono>
#include <cstdint>
#include <iostream>

int main() {
    using Clock = std::chrono::steady_clock;

    std::uint64_t value = 0x123456789abcdefULL;
    std::uint64_t operations = 0;

    const auto start = Clock::now();
    const auto duration = std::chrono::seconds(3);

    while (Clock::now() - start < duration) {
        // 分批检查时间，减少计时操作对结果的影响
        for (int i = 0; i < 1000000; ++i) {
            value ^= value << 13;
            value ^= value >> 7;
            value ^= value << 17;
        }
        operations += 1000000;
    }

    const double seconds =
        std::chrono::duration<double>(Clock::now() - start).count();
    const double mops = operations / seconds / 1000000.0;

    std::cout << "测试时长：" << seconds << " 秒\n"
              << "运算次数：" << operations << '\n'
              << "单线程整数运算速度：" << mops << " Mops/s\n"
              << "校验值：" << value << '\n';

    return 0;
}


