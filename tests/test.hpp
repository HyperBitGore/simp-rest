#pragma once
#include <cassert>
#include <iostream>

#define TEST_ASSERT(condition) \
    do { \
        const bool passed = static_cast<bool>(condition); \
        std::cout << (passed ? "[PASS] " : "[FAIL] ") << #condition << '\n'; \
        assert(passed); \
    } while (false)