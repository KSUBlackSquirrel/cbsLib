/**
 * @file hosttest.cpp
 * @brief Stand-in PROS functions and the test runner's main()
 *
 *     scheduler_tests --list      print every test name
 *     scheduler_tests <name>      run one test; exit code 0 when it passes
 */
#include "hosttest.h"
#include "pros/rtos.hpp"
#include "pros/screen.hpp"

#include <cstdarg>
#include <cstring>

namespace hosttest {

std::uint32_t now = 0;
std::string lastScreenText;
int failures = 0;

std::map<std::string, std::function<void()>>& tests() {
    static std::map<std::string, std::function<void()>> registry;
    return registry;
}

} // namespace hosttest

std::uint32_t pros::millis() { return hosttest::now; }

void pros::delay(std::uint32_t ms) { hosttest::advance(ms); }

std::uint32_t pros::screen::print(pros::text_format_e_t, std::int16_t, const char* fmt, ...) {
    char text[256];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    hosttest::lastScreenText = text;
    std::fprintf(stderr, "[screen] %s\n", text);
    return 1;
}

int main(int argc, char** argv) {
    if (argc == 2 && std::strcmp(argv[1], "--list") == 0) {
        for (const auto& [name, test] : hosttest::tests()) std::printf("%s\n", name.c_str());
        return 0;
    }
    if (argc != 2 || !hosttest::tests().count(argv[1])) {
        std::fprintf(stderr, "usage: %s --list | <test name>\n", argv[0]);
        return 2;
    }
    hosttest::tests()[argv[1]]();
    return hosttest::failures == 0 ? 0 : 1;
}
