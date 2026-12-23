#pragma once

#include <math.h>
#include <stdint.h>

// "Breathing" brightness for the onboard RGB LED: a slow, smooth ramp up and down, used to
// show that the hue is unlocked (the colors are drifting). A locked hue shows solid instead.
// Pure function of time, so it is tested on the host.

namespace breath {

constexpr uint32_t PERIOD_MS = 4000;   // one full breath: up and back down
constexpr uint8_t  MIN_VALUE = 25;     // dimmest point; never fully dark, so the color stays visible
constexpr uint8_t  MAX_VALUE = 75;     // brightest point, and the level of the solid (hue locked) LED

inline uint8_t value(uint32_t nowMs) {
    float phase = (float)(nowMs % PERIOD_MS) / (float)PERIOD_MS;   // 0..1 through the breath
    float x = 0.5f - 0.5f * cosf(6.2831853f * phase);              // 0 -> 1 -> 0, smooth at both ends
    x = x * x;                                                     // eases the dim part: reads as breathing
    return (uint8_t)(MIN_VALUE + (MAX_VALUE - MIN_VALUE) * x + 0.5f);
}

}  // namespace breath
