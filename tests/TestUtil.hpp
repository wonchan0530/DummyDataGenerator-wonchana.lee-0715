#pragma once

#include <cstdlib>
#include <iostream>
#include <string>

#define CHECK(cond, message)                                                     \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << "CHECK FAILED: " << (message) << " (" << #cond << ", "  \
                       << __FILE__ << ":" << __LINE__ << ")\n";                   \
            std::exit(1);                                                        \
        }                                                                        \
    } while (0)

#define CHECK_THROWS(expr, message)                                              \
    do {                                                                         \
        bool threw = false;                                                     \
        try {                                                                    \
            (expr);                                                              \
        } catch (const std::exception&) {                                       \
            threw = true;                                                        \
        }                                                                        \
        CHECK(threw, message);                                                   \
    } while (0)
