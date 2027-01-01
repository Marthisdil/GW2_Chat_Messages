// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Minimal test helper shared by the standalone tests (tests/TestMain.cpp runs them all).

#include <cstdio>

inline int g_TestFailures = 0;
inline int g_TestChecks   = 0;

// Variadic, so a condition may hold a braced list with commas.
#define CHECK(...)                                                                               \
    do {                                                                                         \
        g_TestChecks++;                                                                          \
        if (!(__VA_ARGS__)) { g_TestFailures++; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #__VA_ARGS__); } \
    } while (0)
