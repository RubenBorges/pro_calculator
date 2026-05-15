#pragma once
#include <cctype>
#include <cmath>
#include <format>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "runtime_numeric.hpp"

enum class Kind : char {
  name,
  number,
  end,
  plus = '+',
  minus = '-',
  mul = '*',
  div = '/',
  print = ';',
  assign = '=',
  lp = '(',
  rp = ')',
  comma = ',' // Added for macro argument separation
};

struct CustomMacro {
  std::vector<std::string> parameters;
  std::string body_expression;
};

struct Token {
  Kind kind;
  std::string string_value;
  RuntimeNumeric number_value;
};

inline std::ostream &operator<<(std::ostream &os, const Token &t) {
  switch (t.kind) {
  case Kind::name:
    return os << t.string_value;
  case Kind::number:
    return os << t.number_value;
  case Kind::end:
    return os << "end";
  default:
    return os << static_cast<char>(t.kind);
  }
}

class Token_stream {
  bool owns;
  std::istream *ip;
  Token ct{Kind::end};
  std::vector<Token> buffer;
  int no_of_errors = 0;

public:
  Token_stream() : owns(false), ip(&std::cin) {}
  Token_stream(std::istream &s) : owns(false), ip(&s) {}
  Token_stream(std::istream *p) : owns(true), ip(p) {}

  ~Token_stream() { close(); }

  Token_stream(const Token_stream &) = delete;
  Token_stream &operator=(const Token_stream &) = delete;

  void putback(const Token &t) { buffer.push_back(t); }

  Token get() {
    if (!buffer.empty()) {
      ct = buffer.back();
      buffer.pop_back();
      return ct;
    }

    char ch;
    while (ip->get(ch) && ch != '\n' &&
           std::isspace(static_cast<unsigned char>(ch))) {
    }

    if (!*ip) {
      return ct = {Kind::end};
    }

    switch (ch) {
    case ';':
    case '\n':
      return ct = {Kind::print};
    case '*':
    case '/':
    case '+':
    case '-':
    case '(':
    case ')':
    case '=':
    case ',':
      return ct = {static_cast<Kind>(ch)};

    case '0':
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
    case '6':
    case '7':
    case '8':
    case '9':
    case '.':
      ip->putback(ch);
      *ip >> ct.number_value;
      ct.kind = Kind::number;
      return ct;

    default:
      if (std::isalpha(static_cast<unsigned char>(ch))) {
        ct.string_value = ch;
        while (ip->get(ch) && std::isalnum(static_cast<unsigned char>(ch)))
          ct.string_value += ch;
        ip->putback(ch);
        ct.kind = Kind::name;
        return ct;
      }
      throw std::runtime_error(std::format("bad token: '{}'", ch));
    }
  }

  const Token &current() const { return ct; }
  std::istream *get_ip() const { return ip; }

  void set_input(std::istream &s) {
    close();
    ip = &s;
    owns = false;
    buffer.clear();
  }
  void set_input(std::istream *p) {
    close();
    ip = p;
    owns = true;
    buffer.clear();
  }
  bool check_owns() const { return owns; }

  void error(const std::string &s) {
    no_of_errors++;
    std::cerr << "error: " << s << '\n';
  }

private:
  void close() {
    if (owns) {
      delete ip;
      ip = nullptr;
      owns = false;
    }
  }
};

class calcdriver {
  std::unique_ptr<Token_stream> ts;
  std::unordered_map<std::string, RuntimeNumeric> symbol_table;
  std::unordered_map<std::string, CustomMacro> macro_table;
  // FIX: Change the second parameter to a std::vector named 'args'
  RuntimeNumeric exec_function(const std::string &name,
                               const std::vector<RuntimeNumeric> &args) {

    // 1. If it's a custom macro, evaluate the size of the passed args vector
    if (macro_table.contains(name)) {
      const auto &macro = macro_table[name];
      if (args.size() != macro.parameters.size()) {
        throw std::runtime_error(
            std::format("Macro '{}' expects {} args, got {}", name,
                        macro.parameters.size(), args.size()));
      }
      calcdriver sub;
      sub.symbol_table = this->symbol_table;
      sub.macro_table = this->macro_table;
      for (size_t i = 0; i < args.size(); ++i) {
        sub.symbol_table[macro.parameters[i]] = args[i];
      }
      return sub.evaluate(macro.body_expression);
    }

    // 2. If it's a standard math function, ensure exactly 1 argument was passed
    // in the vector
    if (args.size() != 1) {
      throw std::runtime_error(std::format(
          "Standard function '{}' expects exactly 1 argument", name));
    }

    // Safe extraction: Get the single element out of the vector array before
    // casting to double
    double raw_val = static_cast<double>(args[0]);

    if (name == "sin")
      return std::sin(raw_val);
    if (name == "cos")
      return std::cos(raw_val);
    if (name == "sqrt") {
      if (raw_val < 0)
        throw std::domain_error("sqrt of negative number");
      return std::sqrt(raw_val);
    }
    if (name == "abs")
      return std::abs(raw_val);
    throw std::runtime_error(std::format("unknown function: '{}'", name));
  }

  RuntimeNumeric exec_function(const std::string &name,
                               const RuntimeNumeric &arg) {
    double raw_val = static_cast<double>(arg);
    if (name == "sin")
      return std::sin(raw_val);
    if (name == "cos")
      return std::cos(raw_val);
    if (name == "sqrt") {
      if (raw_val < 0)
        throw std::domain_error("sqrt of negative number");
      return std::sqrt(raw_val);
    }
    if (name == "abs")
      return std::abs(raw_val);
    throw std::runtime_error(std::format("unknown function: '{}'", name));
  }

  RuntimeNumeric prim(bool get, Token_stream &ts_ref) {
    if (get)
      ts_ref.get();

    switch (ts_ref.current().kind) {
    case Kind::number: {
      RuntimeNumeric v = ts_ref.current().number_value;
      ts_ref.get();
      return v;
    }
    case Kind::name: {
      std::string id_name = ts_ref.current().string_value;
      ts_ref.get();
if (ts_ref.current().kind == Kind::lp) {
    std::vector<RuntimeNumeric> args;

    // consume '('
    ts_ref.get();

    // Handle empty argument list: foo()
    if (ts_ref.current().kind != Kind::rp) {
        while (true) {
            args.push_back(expr(false, ts_ref));

            if (ts_ref.current().kind == Kind::comma) {
                ts_ref.get();
                continue;
            }

            if (ts_ref.current().kind == Kind::rp) {
                break;
            }

            throw std::runtime_error(
                "Expected ',' or ')' in argument list");
        }
    }

    // consume ')'
    ts_ref.get();

    return exec_function(id_name, args);
}
      // if (ts_ref.current().kind == Kind::lp) {
      //   RuntimeNumeric inner_arg = expr(true, ts_ref);
      //   if (ts_ref.current().kind != Kind::rp) {
      //     throw std::runtime_error("')' expected after functional arguments");
      //   }
      //   ts_ref.get();
      //   return exec_function(id_name, inner_arg);
      // }

      if (symbol_table.contains(id_name)) {
        return symbol_table[id_name];
      }
      throw std::runtime_error(
          std::format("undefined variable or function: '{}'", id_name));
    }
    case Kind::lp: {
      RuntimeNumeric e = expr(true, ts_ref);
      if (ts_ref.current().kind != Kind::rp)
        throw std::runtime_error("')' expected");
      ts_ref.get();
      return e;
    }
    case Kind::minus:
      return -prim(true, ts_ref);
    case Kind::plus:
      return prim(true, ts_ref);
    default:
      throw std::runtime_error("primary expected");
    }
  }

  RuntimeNumeric term(bool get, Token_stream &ts_ref) {
    RuntimeNumeric left = prim(get, ts_ref);
    for (;;) {
      switch (ts_ref.current().kind) {
      case Kind::mul:
        left *= prim(true, ts_ref);
        break;
      case Kind::div: {
        RuntimeNumeric d = prim(true, ts_ref);
        if (d == 0)
          throw std::runtime_error("divide by zero");
        left /= d;
        break;
      }
      default:
        return left;
      }
    }
  }

  RuntimeNumeric expr(bool get, Token_stream &ts_ref) {
    if (get) {
      ts_ref.get();
    }

    if (ts_ref.current().kind == Kind::name) {
      Token lookahead_name = ts_ref.current();
      Token lookahead_next = ts_ref.get();

      if (lookahead_next.kind == Kind::assign) {
        RuntimeNumeric assigned_val = expr(true, ts_ref);
        symbol_table[lookahead_name.string_value] = assigned_val;
        return assigned_val;
      }

      ts_ref.putback(lookahead_next);
      ts_ref.putback(lookahead_name);
      ts_ref.get();
    }

    RuntimeNumeric left = term(false, ts_ref);
    for (;;) {
      switch (ts_ref.current().kind) {
      case Kind::plus:
        left += term(true, ts_ref);
        break;
      case Kind::minus:
        left -= term(true, ts_ref);
        break;
      default:
        return left;
      }
    }
  }

  void init_constants() {
    symbol_table["pi"] = 3.14159265358979323846;
    symbol_table["e"] = 2.71828182845904523536;
  }

public:
  calcdriver() : ts(std::make_unique<Token_stream>()) { init_constants(); }

  calcdriver(Token_stream *_ts) {
    init_constants();
    if (_ts && _ts->check_owns()) {
      ts = std::unique_ptr<Token_stream>(_ts);
    } else if (_ts) {
      ts = std::make_unique<Token_stream>(*(_ts->get_ip()));
    } else {
      ts = std::make_unique<Token_stream>();
    }
  }

  void addstream(Token_stream *_ts) {
    if (_ts && _ts->check_owns()) {
      ts = std::unique_ptr<Token_stream>(_ts);
    } else if (_ts) {
      ts = std::make_unique<Token_stream>(*(_ts->get_ip()));
    }
  }

  void calculate() {
    while (true) {
      std::cout << "> " << std::flush;
      ts->get();
      if (ts->current().kind == Kind::end)
        break;
      if (ts->current().kind == Kind::print)
        continue;
      try {
        if (ts->current().kind == Kind::name) {
          std::string possible_var = ts->current().string_value;
          ts->get();
          if (ts->current().kind == Kind::assign) {
            RuntimeNumeric val = expr(true, *ts);
            symbol_table[possible_var] = val;
            std::cout << "= " << val << '\n';
            continue;
          }

          ts->putback(ts->current());
          ts->putback(Token{Kind::name, possible_var, RuntimeNumeric(0)});
        }

        RuntimeNumeric result = expr(false, *ts);
        std::cout << "= " << result << '\n';
      } catch (const std::exception &e) {
        std::cerr << "error: " << e.what() << '\n';
        while (ts->current().kind != Kind::print &&
               ts->current().kind != Kind::end) {
          ts->get();
        }
      }
    }
  };
void register_macro(const std::string& signature,
                    const std::string& body_expr)
{
    size_t lp = signature.find('(');
    size_t rp = signature.find(')');

    if (lp == std::string::npos || rp == std::string::npos || rp < lp) {
        throw std::runtime_error("Invalid macro signature");
    }

    std::string name = signature.substr(0, lp);

    // trim trailing whitespace
    while (!name.empty() && std::isspace(name.back())) {
        name.pop_back();
    }

    std::string param_block =
        signature.substr(lp + 1, rp - lp - 1);

    std::vector<std::string> params;

    std::stringstream ps(param_block);
    std::string param;

    while (std::getline(ps, param, ',')) {

        while (!param.empty() &&
               std::isspace(param.front()))
        {
            param.erase(param.begin());
        }

        while (!param.empty() &&
               std::isspace(param.back()))
        {
            param.pop_back();
        }

        if (!param.empty()) {
            params.push_back(param);
        }
    }

    macro_table[name] = CustomMacro{
        params,
        body_expr
    };
}
  // void register_macro(const std::string &signature,
  //                     const std::string &body_expr) {
  //   std::stringstream ss(signature);
  //   std::string name;
  //   std::vector<std::string> params;
  //   char ch;
  //   if (!(ss >> name) || name.empty())
  //     throw std::runtime_error("Invalid signature");
  //   if (ss >> ch && ch == '(') {
  //     std::string param;
  //     while (std::getline(ss, param, ',')) {
  //       while (!param.empty() && std::isspace(param.back()))
  //         param.pop_back();
  //       while (!param.empty() && std::isspace(param.front()))
  //         param.erase(param.begin());
  //       if (!param.empty() && param.back() == ')')
  //         param.pop_back();
  //       if (!param.empty())
  //         params.push_back(param);
  //     }
  //   }
  //   macro_table[name] = CustomMacro{params, body_expr};
  // };
  RuntimeNumeric evaluate(std::string a) {
    size_t assign_pos = a.find('=');
    if (assign_pos != std::string::npos) {
      size_t lp_pos = a.find('(');
      if (lp_pos == std::string::npos || assign_pos < lp_pos) {
        std::stringstream ss(a);
        std::string var_name;
        char eq;
        if (ss >> var_name >> eq && eq == '=') {
          Token_stream ts(ss);
          RuntimeNumeric val = expr(true, ts);
          symbol_table[var_name] = val;
          return val;
        }
      }
    }
    std::stringstream ss(a);
    Token_stream ts(ss);
    return expr(true, ts);
  }
  //  RuntimeNumeric evaluate(std::string a) {
  //       // First, check the first token WITHOUT corrupting the main stream
  //       std::string first_token;
  //       {
  //           std::stringstream temp_ss(a);
  //           temp_ss >> first_token;
  //       }

  //       if (!first_token.empty() && std::isalpha(static_cast<unsigned
  //       char>(first_token[0]))) {
  //           size_t assign_pos = a.find('=');
  //           if (assign_pos != std::string::npos) {
  //               size_t lp_pos = a.find('(');
  //               if (lp_pos == std::string::npos || assign_pos < lp_pos) {
  //                   std::string var_name = first_token;
  //                   if (var_name.back() == '=') {
  //                       var_name.pop_back();
  //                   }

  //                   std::stringstream expr_ss(a.substr(assign_pos + 1));
  //                   Token_stream expr_ts(expr_ss);
  //                   RuntimeNumeric val = expr(true, expr_ts);
  //                   symbol_table[var_name] = val;
  //                   return val;
  //               }
  //           }
  //       }

  //       // Now create a fresh stringstream for parsing
  //       std::stringstream ss(a);
  //       Token_stream local_ts(ss);
  //       return expr(true, local_ts);
  //   }
};
