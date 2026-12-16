// Minimal self-contained test framework (no external libraries needed).
#pragma once

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace testing {

struct TestCase {
    std::string name;
    std::function<void()> body;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& failureCount() {
    static int failures = 0;
    return failures;
}

struct Registrar {
    Registrar(const std::string& name, std::function<void()> body) { registry().push_back({name, std::move(body)}); }
};

template <typename A, typename B>
void checkEqual(const A& actual, const B& expected, const char* expression, const char* file, int line) {
    if (actual == expected) return;
    ++failureCount();
    std::ostringstream message;
    message << "    FAILED " << file << ":" << line << "  " << expression << "\n      actual:   " << actual
            << "\n      expected: " << expected << "\n";
    std::cout << message.str();
}

inline void checkTrue(bool condition, const char* expression, const char* file, int line) {
    if (condition) return;
    ++failureCount();
    std::cout << "    FAILED " << file << ":" << line << "  " << expression << "\n";
}

inline int runAll() {
    int failedTests = 0;
    for (const TestCase& test : registry()) {
        const int before = failureCount();
        try {
            test.body();
        } catch (const std::exception& error) {
            ++failureCount();
            std::cout << "    EXCEPTION: " << error.what() << "\n";
        }
        const bool passed = failureCount() == before;
        if (!passed) ++failedTests;
        std::cout << (passed ? "[PASS] " : "[FAIL] ") << test.name << "\n";
    }
    std::cout << "\n" << registry().size() - failedTests << "/" << registry().size() << " tests passed\n";
    return failedTests == 0 ? 0 : 1;
}

}  // namespace testing

#define TEST_CONCAT_INNER(a, b) a##b
#define TEST_CONCAT(a, b) TEST_CONCAT_INNER(a, b)
#define TEST(name)                                                                       \
    static void TEST_CONCAT(test_fn_, __LINE__)();                                       \
    static const testing::Registrar TEST_CONCAT(test_reg_, __LINE__)(name, TEST_CONCAT(test_fn_, __LINE__)); \
    static void TEST_CONCAT(test_fn_, __LINE__)()

#define CHECK_EQ(actual, expected) testing::checkEqual((actual), (expected), #actual " == " #expected, __FILE__, __LINE__)
#define CHECK(condition) testing::checkTrue((condition), #condition, __FILE__, __LINE__)
#define CHECK_THROWS(statement)                                              \
    do {                                                                     \
        bool threw_ = false;                                                 \
        try { statement; } catch (const std::exception&) { threw_ = true; }  \
        testing::checkTrue(threw_, "throws: " #statement, __FILE__, __LINE__); \
    } while (false)
