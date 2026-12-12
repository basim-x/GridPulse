#pragma once
// Tiny test helper (no framework needed). Every test file has its own main().
#include <cmath>
#include <cstdio>
#include <string>
static int g_failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++g_failures; } } while (0)
#define CHECK_NEAR(a, b, eps) do { double _a=(a), _b=(b); if (std::fabs(_a-_b) > (eps)) { std::printf("  FAIL %s:%d  %s = %f, expected %f\n", __FILE__, __LINE__, #a, _a, _b); ++g_failures; } } while (0)
#define TEST_END() do { std::printf(g_failures ? "FAILED (%d)\n" : "OK\n", g_failures); return g_failures ? 1 : 0; } while (0)
[[maybe_unused]] static std::string dataFile(const char* name) { return std::string(GP_DATA_DIR) + "/" + name; }
