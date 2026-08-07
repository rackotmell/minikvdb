#pragma once

#include <iostream>

namespace testutil
{

inline int& passed()
{
    static int count = 0;
    return count;
}
inline int& failures()
{
    static int count = 0;
    return count;
}
inline void reset()
{
    passed() = 0;
    failures() = 0;
}
inline int testSummary()
{
    std::cout << "CHECK passed: " << passed() << "/" << failures() + passed() << "\n";
    int result = failures() == 0 ? 0 : 1;
    reset();
    return result;
}

} // namespace testutil

#define CHECK(expr) \
    do { \
        if (expr) { \
            testutil::passed()++; \
        } else { \
            testutil::failures()++; \
            std::cerr << "[FAIL]: " #expr " (" << __FILE__ << ":" << __LINE__ << ")\n"; \
        } \
    } while (0)
