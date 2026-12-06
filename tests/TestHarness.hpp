#pragma once
// A tiny test harness so the tests need no download. Usage:
//   TEST(name) { CHECK(condition); CHECK_EQ(actual, expected); }
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace testing {

struct Case {
    std::string           name;
    std::function<void()> run;
};

inline std::vector<Case>& registry() {
    static std::vector<Case> cases;
    return cases;
}

inline int& failures() {
    static int count = 0;
    return count;
}

struct Registrar {
    Registrar(std::string name, std::function<void()> run) { registry().push_back({std::move(name), std::move(run)}); }
};

} // namespace testing

#define TEST(name)                                                        \
    static void test_##name();                                            \
    static const testing::Registrar registrar_##name(#name, test_##name); \
    static void test_##name()

#define CHECK(condition)                                                                        \
    do {                                                                                        \
        if (!(condition)) {                                                                     \
            ++testing::failures();                                                              \
            std::cerr << "  FAILED " << __FILE__ << ":" << __LINE__ << "  " #condition << "\n";  \
        }                                                                                       \
    } while (false)

#define CHECK_EQ(actual, expected)                                                              \
    do {                                                                                        \
        const auto actualValue = (actual);                                                      \
        const auto expectedValue = (expected);                                                  \
        if (!(actualValue == expectedValue)) {                                                  \
            ++testing::failures();                                                              \
            std::cerr << "  FAILED " << __FILE__ << ":" << __LINE__ << "  " #actual " == " #expected \
                      << "  (got " << actualValue << ", expected " << expectedValue << ")\n";   \
        }                                                                                       \
    } while (false)
