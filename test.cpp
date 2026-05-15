#include <iostream>
#include <sstream>
#include "calculator_driver.hpp"

int main() {
    calcdriver calc;
    
    std::cout << "Test 1: Simple number\n";
    try {
        auto res = calc.evaluate("42");
        std::cout << "Result: " << res << "\n\n";
    } catch(const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n\n";
    }
    
    std::cout << "Test 2: Simple addition\n";
    try {
        auto res = calc.evaluate("2 + 3");
        std::cout << "Result: " << res << "\n\n";
    } catch(const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n\n";
    }
    
    std::cout << "Test 3: With multiplication\n";
    try {
        auto res = calc.evaluate("2 + 2 * 10");
        std::cout << "Result: " << res << "\n\n";
    } catch(const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n\n";
    }
    
    std::cout << "Test 4: With pi variable\n";
    try {
        auto res = calc.evaluate("pi * 2");
        std::cout << "Result: " << res << "\n\n";
    } catch(const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n\n";
    }
    
    std::cout << "Test 5: Function call\n";
    try {
        auto res = calc.evaluate("abs(45)");
        std::cout << "Result: " << res << "\n\n";
    } catch(const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n\n";
    }
    
    std::cout << "Test 6: Function with negative\n";
    try {
        auto res = calc.evaluate("abs(-45)");
        std::cout << "Result: " << res << "\n\n";
    } catch(const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n\n";
    }
    
    return 0;
}
