#pragma once

#include <FastLED.h>
#include <stdint.h>

// What every animation provides. A Channel runs the current animation (and, during a
// crossfade, the incoming one too) through this interface, so it never needs to know which
// animation it is. To add one: write a class here, then register it in registry.h.
//
// `primary` is the channel's primary hue (0-255), supplied every frame because it drifts.

class Animation {
public:
    virtual ~Animation() = default;

    virtual void reset() = 0;                                  // start fresh (also run once at boot)
    virtual void update(uint8_t primary) = 0;                      // advance one frame
    virtual void render(CRGB* leds, uint8_t primary) const = 0;    // draw the current frame into leds[holiday::N]
};
