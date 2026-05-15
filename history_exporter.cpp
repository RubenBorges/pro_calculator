#include <string>
#include <format>
#include "runtime_numeric.hpp"

// Strategy 1: JSON Export Formulation
struct JsonHistoryPolicy {
    std::string format_entry(const std::string& expr, const RuntimeNumeric& res) const {
        return std::format(R"({{"expression": "{}", "result": "{}"}})", expr, res);
    }
};

// Strategy 2: CSV Export Formulation
struct CsvHistoryPolicy {
    std::string format_entry(const std::string& expr, const RuntimeNumeric& res) const {
        return std::format("\"{}\",\"{}\"", expr, res);
    }
};
