#include "TestHarness.hpp"

int main() {
    for (const testing::Case& test : testing::registry()) {
        const int before = testing::failures();
        test.run();
        std::cout << (testing::failures() == before ? "[ ok ]   " : "[ FAIL ] ") << test.name << "\n";
    }
    std::cout << testing::registry().size() << " tests, " << testing::failures() << " failed checks\n";
    return testing::failures() == 0 ? 0 : 1;
}
