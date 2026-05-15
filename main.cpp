#include <iostream>
#include <format>
#include <vector>
#include <string>
#include <future>

#include "calculator_history.hpp"
#include "calculator_driver.hpp" 
#include "calculator_async_worker.hpp"

struct JsonHistoryPolicy {
    std::string format_entry(const std::string& expr, const RuntimeNumeric& res) const {
        return std::format(R"({{"expression": "{}", "result": "{}"}})", expr, res);
    }
};

int main() {
    std::cout << "\033[1;32m=== ADVANCED SYSTEM DEPLOYMENT INTEGRATION ===\033[0m\n";

    // 1. Validate Multi-Argument Dynamic Macros
    std::cout << "\n[1] Initializing Macro Definitions...\n";
    calcdriver calculator;
    calculator.register_macro("hypot(x, y)", "sqrt(x*x + y*y)");
    
    RuntimeNumeric macro_res = calculator.evaluate("hypot(3, 4)");
    std::cout << std::format("  Macro Evaluation 'hypot(3, 4)' Result = {}\n", macro_res);

    // 2. Validate Asynchronous Thread Pool Queue & Complex Parsing Stability
    std::cout << "\n[2] Initializing Asynchronous Worker Threads Pool...\n";
    AsyncCalculatorWorker thread_pool(2);
    thread_pool.register_macro("hypot(x, y)", "sqrt(x*x + y*y)");

    CalculatorHistory history_buffer(10);

    // Enqueue mixed scalar calculations, macro execution, and parenthetical equations
    std::future<RuntimeNumeric> f1 = thread_pool.enqueue_calculation("2 + 2 * 10");
    std::future<RuntimeNumeric> f2 = thread_pool.enqueue_calculation("hypot(5, 12)");
    std::future<RuntimeNumeric> f3 = thread_pool.enqueue_calculation("sin(0) + cos(0)");

    std::cout << "  Calculations queued successfully. Processing operations concurrently...\n";

    RuntimeNumeric r1 = f1.get();
    RuntimeNumeric r2 = f2.get();
    RuntimeNumeric r3 = f3.get();

    history_buffer.record("2 + 2 * 10", r1);
    history_buffer.record("hypot(5, 12)", r2);
    history_buffer.record("sin(0) + cos(0)", r3);

    std::cout << std::format("  Async Response 1 Received: {}\n", r1);
    std::cout << std::format("  Async Response 2 (Macro) Received: {}\n", r2);
    std::cout << std::format("  Async Response 3 Received: {}\n", r3);

    // 3. Export History data to confirm standard encapsulation layout
    std::cout << "\n[3] Exporting History Logs via Strategy Formulation (JSON):\n";
    auto json_report = history_buffer.export_data(JsonHistoryPolicy{});
    for (const auto& line : json_report) {
        std::cout << "  " << line << "\n";
    }

    return 0;
};


// #include <iostream>
// #include <format>
// #include <vector>
// #include <string>

// #include "calculator_history.hpp"
// #include "calculator_driver.hpp" 

// // ==========================================
// // Extensible Strategy Export Formulations
// // ==========================================

// // Strategy 1: JSON Export Formulation
// struct JsonHistoryPolicy {
//     [[nodiscard]] std::string format_entry(const std::string& expr, const RuntimeNumeric& res) const {
//         return std::format(R"({{"expression": "{}", "result": "{}"}})", expr, res);
//     }
// };

// // Strategy 2: CSV Export Formulation
// struct CsvHistoryPolicy {
//     [[nodiscard]] std::string format_entry(const std::string& expr, const RuntimeNumeric& res) const {
//         return std::format("\"{}\",\"{}\"", expr, res);
//     }
// };

// // Strategy 3: Local Clean Text Formulation
// struct CleanTextPolicy {
//     [[nodiscard]] std::string format_entry(const std::string& expr, const RuntimeNumeric& res) const {
//         return std::format("Expr: {} -> Res: {}", expr, res);
//     }
// };

// // ==========================================
// // Execution Harness Entry Point
// // ==========================================
// int main() {
//     std::cout << "\033[1;32m=== MODULAR HISTORY MODULE TEST ENGINE ===\033[0m\n";

//     calcdriver calculator;
//     CalculatorHistory history_buffer(5); // Bound capacity to 5 steps max

//     // 1. Process Expressions & Independent Recording
//     std::string expr1 = "2 + 2 * 10";
//     RuntimeNumeric res1 = calculator.evaluate(expr1);
//     history_buffer.record(expr1, res1);

//     std::string expr2 = "pi * 2";
//     RuntimeNumeric res2 = calculator.evaluate(expr2);
//     history_buffer.record(expr2, res2);

//     std::string expr3 = "abs(-45)";
//     RuntimeNumeric res3 = calculator.evaluate(expr3);
//     history_buffer.record(expr3, res3);

//     // 2. Querying Last Execution (Ans Feature Strategy)
//     auto last_calc = history_buffer.get_last();
//     if (last_calc) {
//         std::cout << std::format("Last Result Stored: {}\n", last_calc->result);
//     }

//     // 3. Functional Filtering Strategy (Find only results higher than 10)
//     std::cout << "\nFiltering values > 10:\n";
//     auto high_values = history_buffer.filter([](const HistoryEntry& entry) {
//         return static_cast<double>(entry.result) > 10.0;
//     });

//     for (const auto& entry : high_values) {
//         std::cout << std::format("  Matched: {} = {}\n", entry.expression, entry.result);
//     }

//     // 4. Extensible Serialization Output Profiles Validation
//     std::cout << "\nExporting using Concept Formulation (Clean Text):\n";
//     std::vector<std::string> report_text = history_buffer.export_data(CleanTextPolicy{});
//     for (const auto& line : report_text) {
//         std::cout << "  " << line << "\n";
//     }

//     std::cout << "\nExporting using Concept Formulation (JSON):\n";
//     std::vector<std::string> report_json = history_buffer.export_data(JsonHistoryPolicy{});
//     for (const auto& line : report_json) {
//         std::cout << "  " << line << "\n";
//     }

//     return 0;
// }
