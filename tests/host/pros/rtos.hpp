// Stand-in for PROS's pros/rtos.hpp: a clock the tests control (hosttest::advance)
#pragma once

#include <cstdint>

namespace pros {

std::uint32_t millis();

/// Advances the test clock instead of sleeping
void delay(std::uint32_t ms);

} // namespace pros
