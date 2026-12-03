#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <vector>

std::uint64_t runBenchmark(std::uint64_t count) {
    std::uint64_t value = 0x123456789abcdefULL;
    for (std::uint64_t i = 0; i < count; ++i) {
        value ^= value << 13;
        value ^= value >> 7;
        value ^= value << 17;
    }
    return value;
}

int main() {
    const std::uint64_t iterations = 100000000;
    const int trials = 5;
    std::vector<double> times;
    std::uint64_t checksum = 0;

    for (int i = 0; i < trials; ++i) {
        const auto start = std::chrono::steady_clock::now();
        checksum ^= runBenchmark(iterations);
        const auto end = std::chrono::steady_clock::now();
        const double seconds = std::chrono::duration<double>(end - start).count();
        times.push_back(seconds);
        std::cout << "第 " << (i + 1) << " 轮：" << seconds << " 秒\n";
    }

    std::sort(times.begin(), times.end());
    const double median = times[times.size() / 2];
    std::cout << "中位耗时：" << median << " 秒\n"
              << "速度：" << iterations / median / 1000000.0 << " 百万循环/秒\n"
              << "校验值：" << checksum << '\n';
    return 0;
}