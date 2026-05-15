#include <chrono>
#include <cmath>
#include <future>
#include <iostream>
#include <string>
#include <thread>
#include <vector>
#include <atomic>
#include <cassert>
#include <sstream>

#include "../calculator_driver.hpp"
#include "../calculator_async_worker.hpp"
#include "../calculator_history.hpp"

// ============================================================
// Minimal Production-Style Test Harness
// ============================================================

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST_CASE(name) \
    std::cout << "\n[TEST] " << name << "\n";

#define ASSERT_TRUE(cond) \
    do { \
        if (!(cond)) { \
            std::cerr << "  FAILED: " << #cond \
                      << " at line " << __LINE__ << "\n"; \
            ++tests_failed; \
        } else { \
            ++tests_passed; \
        } \
    } while (0)

#define ASSERT_EQ(a,b) \
    ASSERT_TRUE((a) == (b))

#define ASSERT_NEAR(a,b,eps) \
    ASSERT_TRUE(std::abs((a)-(b)) < (eps))

// ============================================================
// Utilities
// ============================================================

static double as_double(const RuntimeNumeric& n) {
    return static_cast<double>(n);
}

// ============================================================
// Core Arithmetic Tests
// ============================================================

void test_basic_arithmetic() {
    TEST_CASE("Basic Arithmetic");

    calcdriver c;

    ASSERT_EQ(as_double(c.evaluate("2+2")), 4.0);
    ASSERT_EQ(as_double(c.evaluate("5-3")), 2.0);
    ASSERT_EQ(as_double(c.evaluate("8*4")), 32.0);
    ASSERT_EQ(as_double(c.evaluate("20/5")), 4.0);
}

void test_operator_precedence() {
    TEST_CASE("Operator Precedence");

    calcdriver c;

    ASSERT_EQ(as_double(c.evaluate("2+2*10")), 22.0);
    ASSERT_EQ(as_double(c.evaluate("(2+2)*10")), 40.0);
}

void test_unary_operations() {
    TEST_CASE("Unary Operations");

    calcdriver c;

    ASSERT_EQ(as_double(c.evaluate("-5")), -5.0);
    ASSERT_EQ(as_double(c.evaluate("+5")), 5.0);
    ASSERT_EQ(as_double(c.evaluate("-(-5)")), 5.0);
}

void test_floating_point() {
    TEST_CASE("Floating Point");

    calcdriver c;

    ASSERT_NEAR(as_double(c.evaluate("3.14+2.0")), 5.14, 1e-9);
ASSERT_EQ(as_double(c.evaluate("10/4")), 2.0);
ASSERT_NEAR(as_double(c.evaluate("10.0/4")), 2.5, 1e-9);
ASSERT_NEAR(as_double(c.evaluate("10/4.0")), 2.5, 1e-9);
    ASSERT_NEAR(as_double(c.evaluate("sqrt(2)")), std::sqrt(2.0), 1e-9);
}

// ============================================================
// Parenthetical Stability
// ============================================================

void test_parentheses() {
    TEST_CASE("Parentheses");

    calcdriver c;

    ASSERT_EQ(as_double(c.evaluate("((2+3)*(4+5))")), 45.0);
    ASSERT_EQ(as_double(c.evaluate("(((1+2)))")), 3.0);
    ASSERT_EQ(as_double(c.evaluate("((((((5))))))")), 5.0);
}

void test_deep_recursion() {
    TEST_CASE("Deep Recursion");

    calcdriver c;

    std::string expr;

    for (int i = 0; i < 100; ++i)
        expr += "(";

    expr += "1";

    for (int i = 0; i < 100; ++i)
        expr += ")";

    ASSERT_EQ(as_double(c.evaluate(expr)), 1.0);
}

// ============================================================
// Standard Function Tests
// ============================================================

void test_standard_functions() {
    TEST_CASE("Standard Functions");

    calcdriver c;

    ASSERT_NEAR(as_double(c.evaluate("sin(0)")), 0.0, 1e-9);
    ASSERT_NEAR(as_double(c.evaluate("cos(0)")), 1.0, 1e-9);
    ASSERT_NEAR(as_double(c.evaluate("sqrt(25)")), 5.0, 1e-9);
    ASSERT_NEAR(as_double(c.evaluate("abs(-99)")), 99.0, 1e-9);
}

void test_nested_functions() {
    TEST_CASE("Nested Functions");

    calcdriver c;

    ASSERT_NEAR(
        as_double(c.evaluate("sqrt(abs(-25))")),
        5.0,
        1e-9
    );
}

// ============================================================
// Macro Tests
// ============================================================

void test_macros() {
    TEST_CASE("Macros");

    calcdriver c;

    c.register_macro("square(x)", "x*x");
    c.register_macro("hypot(x,y)", "sqrt(x*x+y*y)");
    c.register_macro("avg(a,b)", "(a+b)/2");

    ASSERT_EQ(as_double(c.evaluate("square(5)")), 25.0);
    ASSERT_EQ(as_double(c.evaluate("hypot(3,4)")), 5.0);
    ASSERT_EQ(as_double(c.evaluate("avg(10,20)")), 15.0);
}

void test_nested_macros() {
    TEST_CASE("Nested Macros");

    calcdriver c;

    c.register_macro("square(x)", "x*x");
    c.register_macro("hypot(x,y)", "sqrt(x*x+y*y)");
    c.register_macro("quad(x)", "square(square(x))");

    ASSERT_EQ(as_double(c.evaluate("square(hypot(3,4))")), 25.0);
    ASSERT_EQ(as_double(c.evaluate("quad(2)")), 16.0);
}

void test_macro_standard_function_interop() {
    TEST_CASE("Macro + Standard Function Interop");

    calcdriver c;

    c.register_macro("wave(x)", "sin(x)+cos(x)");

    ASSERT_NEAR(as_double(c.evaluate("wave(0)")), 1.0, 1e-9);
}

// ============================================================
// Variable Assignment
// ============================================================

void test_variable_assignment() {
    TEST_CASE("Variable Assignment");

    calcdriver c;

    ASSERT_EQ(as_double(c.evaluate("x=5")), 5.0);
    ASSERT_EQ(as_double(c.evaluate("x+2")), 7.0);
}

void test_assignment_chains() {
    TEST_CASE("Assignment Chains");

    calcdriver c;

    ASSERT_EQ(as_double(c.evaluate("a=10")), 10.0);
    ASSERT_EQ(as_double(c.evaluate("b=a*2")), 20.0);
    ASSERT_EQ(as_double(c.evaluate("c=b+5")), 25.0);
}

void test_macro_variable_isolation() {
    TEST_CASE("Macro Variable Isolation");

    calcdriver c;

    c.register_macro("square(x)", "x*x");

    c.evaluate("x=100");

    ASSERT_EQ(as_double(c.evaluate("square(5)")), 25.0);
    ASSERT_EQ(as_double(c.evaluate("x")), 100.0);
}

// ============================================================
// Async Worker Tests
// ============================================================

void test_async_basic() {
    TEST_CASE("Async Basic Queue");

    AsyncCalculatorWorker pool(4);

    auto f1 = pool.enqueue_calculation("2+2");
    auto f2 = pool.enqueue_calculation("5*5");
    auto f3 = pool.enqueue_calculation("sqrt(81)");

    ASSERT_EQ(as_double(f1.get()), 4.0);
    ASSERT_EQ(as_double(f2.get()), 25.0);
    ASSERT_EQ(as_double(f3.get()), 9.0);
}

void test_async_macro_execution() {
    TEST_CASE("Async Macro Execution");

    AsyncCalculatorWorker pool(4);

    pool.register_macro("hypot(x,y)", "sqrt(x*x+y*y)");

    auto f1 = pool.enqueue_calculation("hypot(3,4)");
    auto f2 = pool.enqueue_calculation("hypot(5,12)");
    auto f3 = pool.enqueue_calculation("hypot(8,15)");

    ASSERT_EQ(as_double(f1.get()), 5.0);
    ASSERT_EQ(as_double(f2.get()), 13.0);
    ASSERT_EQ(as_double(f3.get()), 17.0);
}

void test_async_large_batch() {
    TEST_CASE("Async Large Batch Queue");

    AsyncCalculatorWorker pool(8);

    constexpr int count = 5000;

    std::vector<std::future<RuntimeNumeric>> futures;

    futures.reserve(count);

    for (int i = 0; i < count; ++i) {
        futures.push_back(pool.enqueue_calculation("2+2"));
    }

    for (auto& f : futures) {
        ASSERT_EQ(as_double(f.get()), 4.0);
    }
}

// ============================================================
// Exception Propagation
// ============================================================

void test_divide_by_zero() {
    TEST_CASE("Divide By Zero");

    calcdriver c;

    bool threw = false;

    try {
        c.evaluate("5/0");
    }
    catch (...) {
        threw = true;
    }

    ASSERT_TRUE(threw);
}

void test_invalid_function() {
    TEST_CASE("Invalid Function");

    calcdriver c;

    bool threw = false;

    try {
        c.evaluate("foobar(5)");
    }
    catch (...) {
        threw = true;
    }

    ASSERT_TRUE(threw);
}

void test_async_exception_propagation() {
    TEST_CASE("Async Exception Propagation");

    AsyncCalculatorWorker pool(2);

    auto f = pool.enqueue_calculation("5/0");

    bool threw = false;

    try {
        f.get();
    }
    catch (...) {
        threw = true;
    }

    ASSERT_TRUE(threw);
}

// ============================================================
// History Tests
// ============================================================

void test_history_capacity() {
    TEST_CASE("History Capacity");

    CalculatorHistory history(3);

    history.record("1", RuntimeNumeric(1));
    history.record("2", RuntimeNumeric(2));
    history.record("3", RuntimeNumeric(3));
    history.record("4", RuntimeNumeric(4));

    ASSERT_EQ(history.size(), static_cast<size_t>(3));

    auto entries = history.get_all();

    ASSERT_EQ(as_double(entries[0].result), 2.0);
    ASSERT_EQ(as_double(entries[1].result), 3.0);
    ASSERT_EQ(as_double(entries[2].result), 4.0);
}

// ============================================================
// Concurrency Stress Tests
// ============================================================

void test_concurrent_load() {
    TEST_CASE("Concurrent Load Stress");

    AsyncCalculatorWorker pool(16);

    constexpr int jobs = 10000;

    std::vector<std::future<RuntimeNumeric>> futures;

    futures.reserve(jobs);

    for (int i = 0; i < jobs; ++i) {
        futures.push_back(
            pool.enqueue_calculation(
                "sqrt(144)+2*5"
            )
        );
    }

    for (auto& f : futures) {
        ASSERT_EQ(as_double(f.get()), 22.0);
    }
}

void test_repeated_pool_creation() {
    TEST_CASE("Repeated Pool Creation");

    for (int i = 0; i < 100; ++i) {
        AsyncCalculatorWorker pool(4);

        auto f = pool.enqueue_calculation("2+2");

        ASSERT_EQ(as_double(f.get()), 4.0);
    }
}

// ============================================================
// Fuzz Tests
// ============================================================

void test_parser_fuzz_inputs() {
    TEST_CASE("Parser Fuzz Inputs");

    calcdriver c;

    std::vector<std::string> fuzz_inputs = {
        "@@@",
        "(((",
        "5+++2",
        "sin()",
        ")(*)(",
        "",
        "sqrt(",
        "1/0",
        "a===5",
        "5****2"
    };

    for (const auto& expr : fuzz_inputs) {
        try {
            c.evaluate(expr);
        }
        catch (...) {
            // expected
        }
    }

    ASSERT_TRUE(true);
}

// ============================================================
// Deterministic Reproducibility
// ============================================================

void test_deterministic_results() {
    TEST_CASE("Deterministic Reproducibility");

    calcdriver c;

    c.register_macro("hypot(x,y)", "sqrt(x*x+y*y)");

    for (int i = 0; i < 10000; ++i) {
        ASSERT_EQ(
            as_double(c.evaluate("hypot(3,4)")),
            5.0
        );
    }
}

// ============================================================
// Benchmarking
// ============================================================

void benchmark_async_throughput() {
    TEST_CASE("Async Throughput Benchmark");

    AsyncCalculatorWorker pool(8);

    constexpr int jobs = 50000;

    std::vector<std::future<RuntimeNumeric>> futures;

    futures.reserve(jobs);

    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < jobs; ++i) {
        futures.push_back(
            pool.enqueue_calculation(
                "sqrt(144)+2*5"
            )
        );
    }

    for (auto& f : futures) {
        f.get();
    }

    auto end = std::chrono::high_resolution_clock::now();

    double seconds = std::chrono::duration<double>(end - start).count();

    std::cout << "  Completed "
              << jobs
              << " operations in "
              << seconds
              << " seconds\n";

    std::cout << "  Throughput: "
              << (jobs / seconds)
              << " ops/sec\n";
}

// ============================================================
// Main Test Runner
// ============================================================

int main() {

    std::cout << "\n";
    std::cout << "============================================\n";
    std::cout << "ASYNC CALCULATOR SYSTEM VALIDATION SUITE\n";
    std::cout << "============================================\n";

    test_basic_arithmetic();
    test_operator_precedence();
    test_unary_operations();
    test_floating_point();

    test_parentheses();
    test_deep_recursion();

    test_standard_functions();
    test_nested_functions();

    test_macros();
    test_nested_macros();
    test_macro_standard_function_interop();

    test_variable_assignment();
    test_assignment_chains();
    test_macro_variable_isolation();

    test_async_basic();
    test_async_macro_execution();
    test_async_large_batch();

    test_divide_by_zero();
    test_invalid_function();
    test_async_exception_propagation();

    test_history_capacity();

    test_concurrent_load();
    test_repeated_pool_creation();

    test_parser_fuzz_inputs();

    test_deterministic_results();

    benchmark_async_throughput();

    std::cout << "\n";
    std::cout << "============================================\n";
    std::cout << "TEST SUMMARY\n";
    std::cout << "============================================\n";

    std::cout << "Passed: " << tests_passed << "\n";
    std::cout << "Failed: " << tests_failed << "\n";

    if (tests_failed == 0) {
        std::cout << "\nALL TESTS PASSED\n";
        return 0;
    }

    std::cout << "\nTEST FAILURES DETECTED\n";

    return 1;
}
