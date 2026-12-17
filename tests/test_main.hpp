#pragma once
// Minimal check helpers for Selene host tests (no external framework).

#include <cmath>
#include <iostream>
#include <string>

namespace selene_test {
inline int& failures() {
    static int count = 0;
    return count;
}

inline void expect(bool condition, const std::string& message) {
    if (!condition) {
        ++failures();
        std::cerr << "FAIL: " << message << '\n';
    }
}

inline void near(double actual, double expected, double epsilon, const std::string& message) {
    if (std::fabs(actual - expected) > epsilon) {
        ++failures();
        std::cerr << "FAIL: " << message << " (got " << actual << ", expected " << expected << ")\n";
    }
}

inline int finish() {
    if (failures() == 0)
        std::cout << "all checks passed\n";
    return failures() == 0 ? 0 : 1;
}
} // namespace selene_test
