#pragma once

#include <stdint.h>

// Constants shared by everything in holiday/ (STRAND_LEDS comes from platformio.ini).

namespace holiday {

constexpr uint16_t N = STRAND_LEDS;   // LEDs per channel
constexpr uint32_t FRAME_MS = 50;     // 20 fps

}  // namespace holiday
