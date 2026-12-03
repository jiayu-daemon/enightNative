#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <thread>
#include <vector>

using Clock = std::chrono::steady_clock;
static_assert(sizeof(double) == sizeof(std::uint64_t), "This test requires 64-bit double.");

template <typename Work>
double measure(unsigned int threadCount, Work work, std::uint64_t& checksum) {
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
            results[i] = work(i);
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

template <typename Work>
void benchmark(const char* name,
               unsigned int threadCount,
               double totalWork,
               double scale,
               const char* unit,
               Work work) {
    std::vector<double> times;
    std::uint64_t checksum = 0;

    for (int i = 0; i < 3; ++i) {
        const double seconds = measure(threadCount, work, checksum);
        times.push_back(seconds);
        std::cout << name << "（" << threadCount << "线程）第"
                  << (i + 1) << "轮：" << seconds << " 秒\n";
    }

    std::sort(times.begin(), times.end());
    const double median = times[times.size() / 2];
    std::cout << "  中位耗时：" << median << " 秒，速度："
              << totalWork / median / scale << " " << unit
              << "，校验值：" << checksum << "\n\n";
}

int main() {
    unsigned int allThreads = std::thread::hardware_concurrency();
    if (allThreads == 0) {
        allThreads = 1;
    }

    const std::uint64_t loopsPerThread = 5000000;
    std::cout << "系统报告的逻辑处理器数：" << allThreads << "\n"
              << "每线程循环次数：" << loopsPerThread << "\n\n";

    benchmark("整数运算", 1, loopsPerThread, 1000000.0, "百万循环/秒",
        [=](unsigned int id) {
            std::uint64_t value = 0x123456789abcdefULL + id;
            for (std::uint64_t i = 0; i < loopsPerThread; ++i) {
                value ^= value << 13;
                value ^= value >> 7;
                value ^= value << 17;
            }
            return value;
        });

    benchmark("浮点运算", 1, loopsPerThread, 1000000.0, "百万循环/秒",
        [=](unsigned int id) {
            double value = 1.0 + id;
            for (std::uint64_t i = 0; i < loopsPerThread; ++i) {
                value = value * 1.0000001 + 0.0000001;
            }
            std::uint64_t bits;
            std::memcpy(&bits, &value, sizeof(bits));
            return bits;
        });

    benchmark("整数运算", allThreads,
        static_cast<double>(loopsPerThread) * allThreads,
        1000000.0, "百万循环/秒",
        [=](unsigned int id) {
            std::uint64_t value = 0x123456789abcdefULL + id;
            for (std::uint64_t i = 0; i < loopsPerThread; ++i) {
                value ^= value << 13;
                value ^= value >> 7;
                value ^= value << 17;
            }
            return value;
        });

    benchmark("浮点运算", allThreads,
        static_cast<double>(loopsPerThread) * allThreads,
        1000000.0, "百万循环/秒",
        [=](unsigned int id) {
            double value = 1.0 + id;
            for (std::uint64_t i = 0; i < loopsPerThread; ++i) {
                value = value * 1.0000001 + 0.0000001;
            }
            std::uint64_t bits;
            std::memcpy(&bits, &value, sizeof(bits));
            return bits;
        });

    const std::size_t elementCount = 4 * 1024 * 1024;
    const int passes = 8;
    std::vector<double> data(elementCount, 1.0);
    const double bytesMoved =
        static_cast<double>(elementCount) * sizeof(double) * passes * 2;

    benchmark("内存读写", allThreads, bytesMoved, 1000000000.0, "GB/秒",
        [&](unsigned int id) {
            const std::size_t begin = elementCount * id / allThreads;
            const std::size_t end = elementCount * (id + 1) / allThreads;
            for (int pass = 0; pass < passes; ++pass) {
                for (std::size_t i = begin; i < end; ++i) {
                    data[i] += 1.0;
                }
            }
            return end > begin
                ? static_cast<std::uint64_t>(data[end - 1])
                : static_cast<std::uint64_t>(id);
        });

    double memoryChecksum = 0.0;
    for (double value : data) {
        memoryChecksum += value;
    }
    std::cout << "内存校验值：" << memoryChecksum << '\n';
    return 0;
}