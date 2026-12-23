#pragma once

#include <stdint.h>
#include "constants.h"

// The channel's color clock: the primary hue drifts once around the wheel every HUE_CYCLE_MS.
// A completed lap is also what times the animations (they last a number of laps).
// The hue can be locked: the displayed hue freezes while the clock keeps running underneath,
// so the animation timing is unaffected, and unlocking continues from the frozen hue.

#ifndef HUE_CYCLE_MS
#define HUE_CYCLE_MS 60000      // one lap of the wheel (1 min)
#endif

class HueClock {
public:
    // startHue: where this channel's hue starts (channels start at slightly different hues)
    void begin(uint8_t startHue) {
        offset = startHue;
        phase = 0;
        locked = false;
    }

    // Advance one frame. Returns true when the clock completes a lap of the wheel.
    bool advance() {
        uint16_t prev = phase;
        phase += STEP;
        return phase < prev;
    }

    // The primary hue (0-255) as displayed now.
    uint8_t hue() const { return locked ? frozen : (uint8_t)((phase >> 8) + offset); }

    void lock() {
        if (locked) return;
        frozen = hue();
        locked = true;
    }

    void unlock() {
        if (!locked) return;
        offset = (uint8_t)(frozen - (uint8_t)(phase >> 8));   // continue from the frozen hue, no jump
        locked = false;
    }

    bool isLocked() const { return locked; }

private:
    static constexpr uint16_t STEP = (uint16_t)((65536UL * holiday::FRAME_MS) / HUE_CYCLE_MS);
    static_assert(HUE_CYCLE_MS >= 1000 && HUE_CYCLE_MS <= 3000000,
                  "HUE_CYCLE_MS must keep the per-frame step between 1 and 65535");

    uint16_t phase = 0;      // top byte = the drifting hue; wraps once per lap
    uint8_t offset = 0;      // per-channel starting color
    uint8_t frozen = 0;      // the displayed hue while locked
    bool locked = false;
};
