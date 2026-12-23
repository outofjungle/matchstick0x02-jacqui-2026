#pragma once

#include <stdint.h>
#include "constants.h"

// Timing of the fade from one animation to the next: FADE_MS long, blended linearly.

#ifndef FADE_MS
#define FADE_MS 30000           // crossfade between animations (30 s)
#endif

class Crossfade {
public:
    void start() { frame = 0; }

    // Blend weight (0-255) of the incoming animation for the current frame.
    uint8_t mix() const { return (uint8_t)((uint32_t)(frame + 1) * 255 / FRAMES); }

    // Step one frame. Returns true when the crossfade has finished.
    bool advance() { return ++frame >= FRAMES; }

private:
    static constexpr uint16_t FRAMES = FADE_MS / holiday::FRAME_MS;
    static_assert(FADE_MS >= (int)holiday::FRAME_MS && FADE_MS / (int)holiday::FRAME_MS <= 65535,
                  "FADE_MS must be between one frame and 65535 frames");

    uint16_t frame = 0;
};
