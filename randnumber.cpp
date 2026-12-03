#include <chrono>
#include <cstdint>
#include <iostream>
#include <random>
#include <string>

std::string base64Encode(const std::string& input) {
    static const char alphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string output;
    unsigned int buffer = 0;
    int bits = -6;

    for (unsigned char byte : input) {
        buffer = (buffer << 8) | byte;
        bits += 8;
        while (bits >= 0) {
            output.push_back(alphabet[(buffer >> bits) & 0x3F]);
            bits -= 6;
        }
    }

    if (bits > -6) {
        output.push_back(alphabet[((buffer << 8) >> (bits + 8)) & 0x3F]);
    }
    while (output.size() % 4 != 0) {
        output.push_back('=');
    }
    return output;
}

int main() {
    int first, second;
    std::cout << "请输入两个0到7之间的整数：";
    if (!(std::cin >> first >> second) ||
        first < 0 || first > 7 || second < 0 || second > 7) {
        std::cerr << "输入无效：两个数都必须在0到7之间。\n";
        return 1;
    }

    const auto now = std::chrono::system_clock::now()
                         .time_since_epoch().count();
    std::random_device rd;
    std::seed_seq seed{
        static_cast<std::uint32_t>(now),
        static_cast<std::uint32_t>(now >> 32),
        static_cast<std::uint32_t>(first),
        static_cast<std::uint32_t>(second),
        rd(), rd(), rd(), rd()
    };
    std::mt19937_64 generator(seed);
    std::uniform_int_distribution<std::uint64_t> distribution(0, 999999999);
    const std::uint64_t secret = distribution(generator);

    std::cout << "输入的两个数：" << first << " 和 " << second << '\n';
    std::cout << "密令的Base64编码："
              << base64Encode(std::to_string(secret)) << '\n';
    return 0;
}