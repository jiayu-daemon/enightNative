#include <iostream>
#include <stdexcept>
#include <string>

bool parseNaturalNumber(const std::string& text, unsigned long long& value) {
    if (text.empty()) {
        return false;
    }

    for (char ch : text) {
        if (ch < '0' || ch > '9') {
            return false;
        }
    }

    try {
        std::size_t parsedLength = 0;
        value = std::stoull(text, &parsedLength);
        return parsedLength == text.size();
    } catch (const std::out_of_range&) {
        return false;
    }
}

int main() {
    std::string firstInput;
    std::string secondInput;
    std::cout << "请输入两个自然数：";

    if (!(std::cin >> firstInput >> secondInput)) {
        std::cerr << "输入无效，请输入两个非负整数。\n";
        return 1;
    }

    unsigned long long firstNumber;
    unsigned long long secondNumber;
    if (!parseNaturalNumber(firstInput, firstNumber) ||
        !parseNaturalNumber(secondInput, secondNumber)) {
        std::cerr << "输入无效，请输入两个非负整数。\n";
        return 1;
    }

    const unsigned long long quotient = firstNumber % 8;
    const unsigned long long remainder = secondNumber % 8;

    std::cout << firstNumber << " 除以 8 的结果：" << quotient << '\n';
    std::cout << secondNumber << " 对 8 求余的结果：" << remainder << '\n';
    return 0;
}