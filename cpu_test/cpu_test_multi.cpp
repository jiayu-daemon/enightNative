#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>

using Clock = std::chrono::steady_clock;

std::uint64_t runWork(std::uint64_t count, std::uint64_t seed) {
    std::uint64_t value = seed;
    for (std::uint64_t i = 0; i < count; ++i) {
        value ^= value << 13;
        value ^= value >> 7;
        value ^= value << 17;
    }
    return value;
}

double runTrial(unsigned int threadCount,
                std::uint64_t workPerThread,
                std::uint64_t& checksum) {
    std::atomic<unsigned int> ready(0);
    std::atomic<bool> start(false);
    std::vector<std::uint64_t> results(threadCount);
    std::vector<std::thread> workers;
    workers.reserve(threadCount);

    for (unsigned int i = 0; i < threadCount; ++i) {
        workers.emplace_back([&, i]() {
            ready.fetch_add(1, std::memory_order_release);
            while (!start.load(std::memory_order_acquire)) {
                std::this_thread::yield();
            }
            results[i] = runWork(workPerThread, 0x123456789abcdefULL + i);
        });
    }

    while (ready.load(std::memory_order_acquire) != threadCount) {
        std::this_thread::yield();
    }

    const auto begin = Clock::now();
    start.store(true, std::memory_order_release);
    for (auto& worker : workers) {
        worker.join();
    }
    const auto end = Clock::now();

    checksum = 0;
    for (std::uint64_t result : results) {
        checksum ^= result;
    }
    return std::chrono::duration<double>(end - begin).count();
}

int main() {
    unsigned int threadCount = std::thread::hardware_concurrency();
    if (threadCount == 0) {
        threadCount = 1;
    }

    const std::uint64_t workPerThread = 20000000;
    const int trials = 5;
    std::uint64_t checksum = 0;
    std::vector<double> times;

    std::cout << "线程数：" << threadCount << "\n"
              << "每线程循环次数：" << workPerThread << "\n";

    for (int i = 0; i < trials; ++i) {
        const double seconds = runTrial(threadCount, workPerThread, checksum);
        times.push_back(seconds);
        std::cout << "第 " << (i + 1) << " 轮：" << seconds << " 秒\n";
    }

    std::sort(times.begin(), times.end());
    const double median = times[times.size() / 2];
    const double totalIterations = static_cast<double>(workPerThread) * threadCount;
    std::cout << "中位耗时：" << median << " 秒\n"
              << "多线程速度：" << totalIterations / median / 1000000.0
              << " 百万循环/秒\n"
              << "校验值：" << checksum << '\n';
    return 0;
}