#include <chrono>
#include <cstdint>
#include <iostream>

int main() {
    using Clock = std::chrono::steady_clock;
    std::uint64_t value = 0x123456789abcdefULL;
    std::uint64_t iterations = 0;
    const auto start = Clock::now();
    const auto duration = std::chrono::seconds(3);

    while (Clock::now() - start < duration) {
        for (int i = 0; i < 1000000; ++i) {
            value ^= value << 13;
            value ^= value >> 7;
            value ^= value << 17;
        }
        iterations += 1000000;
    }

    const double seconds = std::chrono::duration<double>(Clock::now() - start).count();
    std::cout << "时长：" << seconds << " 秒\n"
              << "循环次数：" << iterations << "\n"
              << "单线程速度：" << iterations / seconds / 1000000.0 << " 百万循环/秒\n"
              << "校验值：" << value << '\n';
    return 0;
}