// Stand-in for PROS's pros/screen.hpp: print() records the text (hosttest::lastScreenText)
// and copies it to stderr
#pragma once

#include <cstdint>

namespace pros {

enum text_format_e_t { E_TEXT_SMALL, E_TEXT_MEDIUM, E_TEXT_LARGE, E_TEXT_MEDIUM_CENTER, E_TEXT_LARGE_CENTER };

namespace screen {

std::uint32_t print(text_format_e_t format, std::int16_t line, const char* fmt, ...);

} // namespace screen
} // namespace pros
