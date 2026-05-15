#pragma once 

#include <concepts>
#include <iostream>
#include <stdexcept>
#include <string>
#include <variant>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <format>
#include <vector>
#include <sstream>
// ==========================================
// C++20 Concepts Definition
// ==========================================
template <typename T>
concept StandardNumeric = std::integral<T> || std::floating_point<T>;

enum class NumericType { Int, Float, Double };

struct RuntimeNumeric {
  std::variant<int, float, double> value;

  // ==========================================
  // Constructors & Assignments
  // ==========================================
  constexpr RuntimeNumeric() noexcept : value(0) {}

  constexpr RuntimeNumeric(StandardNumeric auto v) noexcept : value(v) {}

  template <StandardNumeric T>
  [[nodiscard]] explicit constexpr operator T() const noexcept {
    return std::visit(
        [](auto &&arg) noexcept -> T { return static_cast<T>(arg); }, value);
  }

  constexpr RuntimeNumeric &operator=(StandardNumeric auto v) noexcept {
    value = v;
    return *this;
  }

  // ==========================================
  // Swap Support
  // ==========================================
  friend void swap(RuntimeNumeric &lhs, RuntimeNumeric &rhs) noexcept {
    using std::swap;
    swap(lhs.value, rhs.value);
  }

  // ==========================================
  // Metadata Type Checking
  // ==========================================
  [[nodiscard]] constexpr NumericType get_type() const noexcept {
    return std::visit(
        [](auto &&arg) noexcept -> NumericType {
          using T = std::decay_t<decltype(arg)>;
          if constexpr (std::is_same_v<T, int>)
            return NumericType::Int;
          else if constexpr (std::is_same_v<T, float>)
            return NumericType::Float;
          else
            return NumericType::Double;
        },
        value);
  }

  // ==========================================
  // Unary Operators
  // ==========================================
  [[nodiscard]] constexpr RuntimeNumeric operator-() const noexcept {
    return std::visit([](auto &&arg) noexcept { return RuntimeNumeric(-arg); },
                      value);
  }

  [[nodiscard]] constexpr RuntimeNumeric operator+() const noexcept {
    return *this;
  }

  constexpr RuntimeNumeric &operator++() noexcept {
    std::visit([](auto &&arg) noexcept { ++arg; }, value);
    return *this;
  }

  constexpr RuntimeNumeric &operator--() noexcept {
    std::visit([](auto &&arg) noexcept { --arg; }, value);
    return *this;
  }

  [[nodiscard]] constexpr RuntimeNumeric operator++(int) noexcept {
    RuntimeNumeric temp = *this;
    ++(*this);
    return temp;
  }

  [[nodiscard]] constexpr RuntimeNumeric operator--(int) noexcept {
    RuntimeNumeric temp = *this;
    --(*this);
    return temp;
  }

  // ==========================================
  // Core Arithmetic (RuntimeNumeric vs RuntimeNumeric)
  // ==========================================
  [[nodiscard]] constexpr RuntimeNumeric
  operator+(const RuntimeNumeric &other) const noexcept {
    return std::visit(
        [](auto &&lhs, auto &&rhs) noexcept {
          return RuntimeNumeric(lhs + rhs);
        },
        value, other.value);
  }

  [[nodiscard]] constexpr RuntimeNumeric
  operator-(const RuntimeNumeric &other) const noexcept {
    return std::visit(
        [](auto &&lhs, auto &&rhs) noexcept {
          return RuntimeNumeric(lhs - rhs);
        },
        value, other.value);
  }

  [[nodiscard]] constexpr RuntimeNumeric
  operator*(const RuntimeNumeric &other) const noexcept {
    return std::visit(
        [](auto &&lhs, auto &&rhs) noexcept {
          return RuntimeNumeric(lhs * rhs);
        },
        value, other.value);
  }

  [[nodiscard]] constexpr RuntimeNumeric
  operator/(const RuntimeNumeric &other) const noexcept {
    return std::visit(
        [](auto &&lhs, auto &&rhs) noexcept {
          return RuntimeNumeric(lhs / rhs);
        },
        value, other.value);
  }

  [[nodiscard]] constexpr RuntimeNumeric
  operator%(const RuntimeNumeric &other) const {
    return std::visit(
        [](auto &&lhs, auto &&rhs) -> RuntimeNumeric {
          if constexpr (std::is_integral_v<std::decay_t<decltype(lhs)>> &&
                        std::is_integral_v<std::decay_t<decltype(rhs)>>) {
            return RuntimeNumeric(lhs % rhs);
          } else {
            throw std::domain_error("Modulo operation requires integer types.");
          }
        },
        value, other.value);
  }

  // ==========================================
  // Bitwise Arithmetic (RuntimeNumeric vs RuntimeNumeric)
  // ==========================================
  [[nodiscard]] constexpr RuntimeNumeric operator~() const {
    return std::visit(
        [](auto &&arg) -> RuntimeNumeric {
          if constexpr (std::is_integral_v<std::decay_t<decltype(arg)>>)
            return RuntimeNumeric(~arg);
          else
            throw std::domain_error("Bitwise NOT requires integer type.");
        },
        value);
  }

  [[nodiscard]] constexpr RuntimeNumeric
  operator&(const RuntimeNumeric &other) const {
    return std::visit(
        [](auto &&lhs, auto &&rhs) -> RuntimeNumeric {
          if constexpr (std::is_integral_v<std::decay_t<decltype(lhs)>> &&
                        std::is_integral_v<std::decay_t<decltype(rhs)>>)
            return RuntimeNumeric(lhs & rhs);
          else
            throw std::domain_error("Bitwise AND requires integer types.");
        },
        value, other.value);
  }

  [[nodiscard]] constexpr RuntimeNumeric
  operator|(const RuntimeNumeric &other) const {
    return std::visit(
        [](auto &&lhs, auto &&rhs) -> RuntimeNumeric {
          if constexpr (std::is_integral_v<std::decay_t<decltype(lhs)>> &&
                        std::is_integral_v<std::decay_t<decltype(rhs)>>)
            return RuntimeNumeric(lhs | rhs);
          else
            throw std::domain_error("Bitwise OR requires integer types.");
        },
        value, other.value);
  }

  [[nodiscard]] constexpr RuntimeNumeric
  operator^(const RuntimeNumeric &other) const {
    return std::visit(
        [](auto &&lhs, auto &&rhs) -> RuntimeNumeric {
          if constexpr (std::is_integral_v<std::decay_t<decltype(lhs)>> &&
                        std::is_integral_v<std::decay_t<decltype(rhs)>>)
            return RuntimeNumeric(lhs ^ rhs);
          else
            throw std::domain_error("Bitwise XOR requires integer types.");
        },
        value, other.value);
  }

  [[nodiscard]] constexpr RuntimeNumeric
  operator<<(const RuntimeNumeric &other) const {
    return std::visit(
        [](auto &&lhs, auto &&rhs) -> RuntimeNumeric {
          if constexpr (std::is_integral_v<std::decay_t<decltype(lhs)>> &&
                        std::is_integral_v<std::decay_t<decltype(rhs)>>)
            return RuntimeNumeric(lhs << rhs);
          else
            throw std::domain_error(
                "Bitwise Left Shift requires integer types.");
        },
        value, other.value);
  }

  [[nodiscard]] constexpr RuntimeNumeric
  operator>>(const RuntimeNumeric &other) const {
    return std::visit(
        [](auto &&lhs, auto &&rhs) -> RuntimeNumeric {
          if constexpr (std::is_integral_v<std::decay_t<decltype(lhs)>> &&
                        std::is_integral_v<std::decay_t<decltype(rhs)>>)
            return RuntimeNumeric(lhs >> rhs);
          else
            throw std::domain_error(
                "Bitwise Right Shift requires integer types.");
        },
        value, other.value);
  }

  // ==========================================
  // Compound Assignment Operators
  // ==========================================
  constexpr RuntimeNumeric &operator+=(const RuntimeNumeric &other) noexcept {
    return *this = *this + other;
  }
  constexpr RuntimeNumeric &operator-=(const RuntimeNumeric &other) noexcept {
    return *this = *this - other;
  }
  constexpr RuntimeNumeric &operator*=(const RuntimeNumeric &other) noexcept {
    return *this = *this * other;
  }
  constexpr RuntimeNumeric &operator/=(const RuntimeNumeric &other) noexcept {
    return *this = *this / other;
  }
  constexpr RuntimeNumeric &operator%=(const RuntimeNumeric &other) {
    return *this = *this % other;
  }
  constexpr RuntimeNumeric &operator&=(const RuntimeNumeric &other) {
    return *this = *this & other;
  }
  constexpr RuntimeNumeric &operator|=(const RuntimeNumeric &other) {
    return *this = *this | other;
  }
  constexpr RuntimeNumeric &operator^=(const RuntimeNumeric &other) {
    return *this = *this ^ other;
  }
  constexpr RuntimeNumeric &operator<<=(const RuntimeNumeric &other) {
    return *this = *this << other;
  }
  constexpr RuntimeNumeric &operator>>=(const RuntimeNumeric &other) {
    return *this = *this >> other;
  }

  constexpr RuntimeNumeric &operator+=(StandardNumeric auto v) noexcept {
    return *this = *this + RuntimeNumeric(v);
  }
  constexpr RuntimeNumeric &operator-=(StandardNumeric auto v) noexcept {
    return *this = *this - RuntimeNumeric(v);
  }
  constexpr RuntimeNumeric &operator*=(StandardNumeric auto v) noexcept {
    return *this = *this * RuntimeNumeric(v);
  }
  constexpr RuntimeNumeric &operator/=(StandardNumeric auto v) noexcept {
    return *this = *this / RuntimeNumeric(v);
  }
  constexpr RuntimeNumeric &operator%=(StandardNumeric auto v) {
    return *this = *this % RuntimeNumeric(v);
  }

  // ==========================================
  // Non-member Symmetric Scalar Overloads
  // ==========================================
  [[nodiscard]] friend constexpr RuntimeNumeric
  operator+(StandardNumeric auto lhs, const RuntimeNumeric &rhs) noexcept {
    return RuntimeNumeric(lhs) + rhs;
  }
  [[nodiscard]] friend constexpr RuntimeNumeric
  operator+(const RuntimeNumeric &lhs, StandardNumeric auto rhs) noexcept {
    return lhs + RuntimeNumeric(rhs);
  }

  [[nodiscard]] friend constexpr RuntimeNumeric
  operator-(StandardNumeric auto lhs, const RuntimeNumeric &rhs) noexcept {
    return RuntimeNumeric(lhs) - rhs;
  }
  [[nodiscard]] friend constexpr RuntimeNumeric
  operator-(const RuntimeNumeric &lhs, StandardNumeric auto rhs) noexcept {
    return lhs - RuntimeNumeric(rhs);
  }

  [[nodiscard]] friend constexpr RuntimeNumeric
  operator*(StandardNumeric auto lhs, const RuntimeNumeric &rhs) noexcept {
    return RuntimeNumeric(lhs) * rhs;
  }
  [[nodiscard]] friend constexpr RuntimeNumeric
  operator*(const RuntimeNumeric &lhs, StandardNumeric auto rhs) noexcept {
    return lhs * RuntimeNumeric(rhs);
  }

  [[nodiscard]] friend constexpr RuntimeNumeric
  operator/(StandardNumeric auto lhs, const RuntimeNumeric &rhs) noexcept {
    return RuntimeNumeric(lhs) / rhs;
  }
  [[nodiscard]] friend constexpr RuntimeNumeric
  operator/(const RuntimeNumeric &lhs, StandardNumeric auto rhs) noexcept {
    return lhs / RuntimeNumeric(rhs);
  }

  [[nodiscard]] friend constexpr RuntimeNumeric
  operator%(StandardNumeric auto lhs, const RuntimeNumeric &rhs) {
    return RuntimeNumeric(lhs) % rhs;
  }
  [[nodiscard]] friend constexpr RuntimeNumeric
  operator%(const RuntimeNumeric &lhs, StandardNumeric auto rhs) {
    return lhs % RuntimeNumeric(rhs);
  }

  // ==========================================
  // Comparison Operators (RuntimeNumeric vs RuntimeNumeric)
  // ==========================================
  [[nodiscard]] constexpr bool
  operator==(const RuntimeNumeric &other) const noexcept {
    return std::visit(
        [](auto &&lhs, auto &&rhs) noexcept { return lhs == rhs; }, value,
        other.value);
  }
  [[nodiscard]] constexpr bool
  operator!=(const RuntimeNumeric &other) const noexcept {
    return !(*this == other);
  }

  [[nodiscard]] constexpr bool
  operator<(const RuntimeNumeric &other) const noexcept {
    return std::visit([](auto &&lhs, auto &&rhs) noexcept { return lhs < rhs; },
                      value, other.value);
  }
  [[nodiscard]] constexpr bool
  operator<=(const RuntimeNumeric &other) const noexcept {
    return std::visit(
        [](auto &&lhs, auto &&rhs) noexcept { return lhs <= rhs; }, value,
        other.value);
  }
  [[nodiscard]] constexpr bool
  operator>(const RuntimeNumeric &other) const noexcept {
    return std::visit([](auto &&lhs, auto &&rhs) noexcept { return lhs > rhs; },
                      value, other.value);
  }
  [[nodiscard]] constexpr bool
  operator>=(const RuntimeNumeric &other) const noexcept {
    return std::visit(
        [](auto &&lhs, auto &&rhs) noexcept { return lhs >= rhs; }, value,
        other.value);
  }

  // ==========================================
  // Global Scalar Comparison Overloads
  // ==========================================
  [[nodiscard]] constexpr bool
  operator==(StandardNumeric auto scalar) const noexcept {
    return std::visit([scalar](auto &&iv) noexcept { return iv == scalar; },
                      value);
  }
  [[nodiscard]] constexpr bool
  operator!=(StandardNumeric auto scalar) const noexcept {
    return !(*this == scalar);
  }
  [[nodiscard]] constexpr bool
  operator<(StandardNumeric auto scalar) const noexcept {
    return std::visit([scalar](auto &&iv) noexcept { return iv < scalar; },
                      value);
  }
  [[nodiscard]] constexpr bool
  operator<=(StandardNumeric auto scalar) const noexcept {
    return std::visit([scalar](auto &&iv) noexcept { return iv <= scalar; },
                      value);
  }
  [[nodiscard]] constexpr bool
  operator>(StandardNumeric auto scalar) const noexcept {
    return std::visit([scalar](auto &&iv) noexcept { return iv > scalar; },
                      value);
  }
  [[nodiscard]] constexpr bool
  operator>=(StandardNumeric auto scalar) const noexcept {
    return std::visit([scalar](auto &&iv) noexcept { return iv >= scalar; },
                      value);
  }

  [[nodiscard]] friend constexpr bool
  operator==(StandardNumeric auto scalar, const RuntimeNumeric &rhs) noexcept {
    return rhs == scalar;
  }
  [[nodiscard]] friend constexpr bool
  operator!=(StandardNumeric auto scalar, const RuntimeNumeric &rhs) noexcept {
    return !(rhs == scalar);
  }
  [[nodiscard]] friend constexpr bool
  operator<(StandardNumeric auto scalar, const RuntimeNumeric &rhs) noexcept {
    return rhs > scalar;
  }
  [[nodiscard]] friend constexpr bool
  operator<=(StandardNumeric auto scalar, const RuntimeNumeric &rhs) noexcept {
    return rhs >= scalar;
  }
  [[nodiscard]] friend constexpr bool
  operator>(StandardNumeric auto scalar, const RuntimeNumeric &rhs) noexcept {
    return rhs < scalar;
  }
  [[nodiscard]] friend constexpr bool
  operator>=(StandardNumeric auto scalar, const RuntimeNumeric &rhs) noexcept {
    return rhs <= scalar;
  }
  // ==========================================
  // IO Stream Operators
  // ==========================================
  friend std::istream &operator>>(std::istream &is, RuntimeNumeric &num) {
    char ch;
    
    // Skip leading whitespace cleanly using standard stream behaviors
    while (is.get(ch) && std::isspace(static_cast<unsigned char>(ch))) {}
    
    if (!is) return is;
    
    int sign = 1;
    std::string num_str;
    
    // Process an optional algebraic sign prefix
    if (ch == '-') {
      sign = -1;
      // Peek ahead to ensure a number follows the negative sign
      int next_ch = is.peek();
      if (next_ch == EOF || (!std::isdigit(next_ch) && next_ch != '.')) {
          is.setstate(std::ios::failbit);
          return is;
      }
    } else if (ch == '+') {
      int next_ch = is.peek();
      if (next_ch == EOF || (!std::isdigit(next_ch) && next_ch != '.')) {
          is.setstate(std::ios::failbit);
          return is;
      }
    } else {
      // If it's a valid digit or decimal start, seed our collector string
      if (std::isdigit(static_cast<unsigned char>(ch)) || ch == '.') {
          num_str += ch;
      } else {
          is.putback(ch);
          is.setstate(std::ios::failbit);
          return is;
      }
    }
    
    bool has_dot = (ch == '.');
    bool has_digit = std::isdigit(static_cast<unsigned char>(ch));
    
    // Safe extraction loop using non-destructive peek operations
    while (true) {
      int next_raw = is.peek();
      if (next_raw == EOF) break;
      
      char next_ch = static_cast<char>(next_raw);
      if (std::isdigit(static_cast<unsigned char>(next_ch))) {
        has_digit = true;
        num_str += next_ch;
        is.get(ch); // Safe extraction now that we've verified the digit
      } else if (next_ch == '.') {
        if (has_dot) break; // Terminate on secondary dot encounters
        has_dot = true;
        num_str += next_ch;
        is.get(ch);
      } else {
        break; // Stop immediately upon matching braces ')', labels, or operators
      }
    }
    
    if (!has_digit) {
      is.setstate(std::ios::failbit);
      return is;
    }
    
    try {
      if (!has_dot) {
        num.value = static_cast<int>(sign * std::stoi(num_str));
      } else {
        num.value = sign * std::stod(num_str);
      }
    } catch (...) {
      is.setstate(std::ios::failbit);
    }
    
    return is;
  }

  friend std::ostream &operator<<(std::ostream &os, const RuntimeNumeric &num) {
    std::visit([&os](auto &&arg) { os << arg; }, num.value);
    return os;
  }
};

namespace std {
    template <>
    struct hash<RuntimeNumeric> {
        [[nodiscard]] size_t operator()(const RuntimeNumeric& num) const noexcept {
            return std::visit([](auto&& arg) noexcept -> size_t {
                // Normalize values to double to guarantee identical hash signatures for identical mathematical values
                return std::hash<double>{}(static_cast<double>(arg));
            }, num.value);
        }
    };
    
    template <>
    struct formatter<RuntimeNumeric> : std::formatter<std::string> {
        // MUST BE CONSTEXPR: Allows compile-time format string validation
        constexpr auto parse(format_parse_context& ctx) { 
            return formatter<std::string>::parse(ctx); 
        }

        auto format(const RuntimeNumeric& num, format_context& ctx) const {
            std::string s = std::visit([](auto&& arg) { return std::format("{}", arg); }, num.value);
            return formatter<std::string>::format(s, ctx);
        }
    };
}