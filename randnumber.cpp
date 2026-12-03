#include <iostream>
#include <random>

int main() {
    std::random_device rd;
    std::mt19937 generator(rd());
    std::uniform_int_distribution<int> distribution(1, 100);

    int number1 = distribution(generator);
    int number2 = distribution(generator);

    int quotient = number1 / 8;   // Integer division
    int remainder = number2 % 8;  // Remainder after division by 8

    std::cout << "Random number 1: " << number1
              << ", divided by 8: " << quotient << '\n';
    std::cout << "Random number 2: " << number2
              << ", remainder modulo 8: " << remainder << '\n';

    return 0;
}