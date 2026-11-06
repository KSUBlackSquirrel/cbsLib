/**
 * @file hosttest.h
 * @brief Host-side test support for the Command-Based Scheduler
 *
 * The library compiles on a desktop compiler against the stand-in PROS headers
 * in tests/host/pros/. This header gives tests control over those stand-ins
 * (the clock, controller buttons and sticks, the brain screen) and a small
 * test registry: each test runs in its own process, so every test starts with
 * a fresh Scheduler singleton.
 *
 *     TEST(schedulesCommand) {
 *         EXPECT(Scheduler::getInstance().empty());
 *     }
 */
#pragma once

#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <string>

namespace hosttest {

/// Milliseconds since the program started, as returned by pros::millis()
extern std::uint32_t now;

/// Move the clock forward
inline void advance(std::uint32_t ms) { now += ms; }

/// Last line printed with pros::screen::print()
extern std::string lastScreenText;

/// Registered tests, by name
std::map<std::string, std::function<void()>>& tests();

struct Registrar {
    Registrar(const char* name, std::function<void()> test) { tests()[name] = std::move(test); }
};

/// Number of failed EXPECTs in the running test
extern int failures;

inline void fail(const char* file, int line, const char* expression) {
    std::fprintf(stderr, "%s:%d: EXPECT(%s) failed\n", file, line, expression);
    ++failures;
}

} // namespace hosttest

#define TEST(name)                                                         \
    static void name();                                                    \
    static hosttest::Registrar registrar_##name(#name, name);              \
    static void name()

#define EXPECT(condition) \
    do { if (!(condition)) hosttest::fail(__FILE__, __LINE__, #condition); } while (0)
