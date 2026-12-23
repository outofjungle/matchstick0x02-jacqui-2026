#pragma once

#include "common.h"
#include "triadic_rain.h"
#include "triadic_twinkle.h"

// One independent strand: its own LED buffer, rain/twinkle animations, hue clock,
// lap counter and crossfade. Overridable from platformio.ini.

#ifndef HUE_CYCLE_MS
#define HUE_CYCLE_MS 60000      // one lap of the wheel (1 min)
#endif
#ifndef FADE_MS
#define FADE_MS 30000           // crossfade between animations (30 s)
#endif
#ifndef RAIN_LAPS
#define RAIN_LAPS 1
#endif
#ifndef TWINKLE_LAPS
#define TWINKLE_LAPS 1
#endif
static_assert(RAIN_LAPS >= 1 && TWINKLE_LAPS >= 1, "lap counts must be >= 1");

class Channel {
public:
    CRGB leds[STRAND_LEDS];   // output buffer, handed to FastLED

    void begin(const char* channelName) {
        name = channelName;
        rain.begin();
        twinkle.begin();
    }

    // True when a button tap can switch this channel's animation.
    bool canToggle() const { return !fading; }

    void toggleAnimation() { startFade(); }

    // Render one frame into `leds` (caller runs FastLED.show()).
    void frame() {
        uint8_t hue = huePhase >> 8;
        Mode next = (mode == RAIN) ? TWINKLE : RAIN;

        updateMode(mode, hue);
        if (fading) updateMode(next, hue);

        if (!fading) {
            renderMode(mode, leds, hue);
        } else {
            renderMode(mode, bufA, hue);
            renderMode(next, bufB, hue);
            uint8_t mix = (uint8_t)((uint32_t)(fadeFrame + 1) * 255 / FADE_FRAMES);
            for (uint16_t i = 0; i < STRAND_LEDS; i++) leds[i] = blend(bufA[i], bufB[i], mix);

            if (++fadeFrame >= FADE_FRAMES) {
                fading = false;
                mode = next;
            }
        }

        // Advance the hue; a wrap means a full lap. Switch once the configured lap count is reached.
        uint16_t prev = huePhase;
        huePhase += HUE_STEP;
        if (huePhase < prev && !fading) {
            lapsInMode++;
            uint16_t lapsWanted = (mode == RAIN) ? RAIN_LAPS : TWINKLE_LAPS;
            Serial.printf("%s: lap %u/%u of %s\n", name, lapsInMode, lapsWanted, MODE_NAMES[mode]);
            if (lapsInMode >= lapsWanted) startFade();
        }
    }

private:
    enum Mode : uint8_t { RAIN, TWINKLE };
    static constexpr const char* MODE_NAMES[] = { "rain", "twinkle" };

    static constexpr uint16_t HUE_STEP = (uint16_t)((65536UL * holiday::FRAME_MS) / HUE_CYCLE_MS);
    static constexpr uint16_t FADE_FRAMES = FADE_MS / holiday::FRAME_MS;

    const char* name = "";
    TriadicRain rain;
    TriadicTwinkle twinkle;
    CRGB bufA[STRAND_LEDS];   // outgoing animation during a fade
    CRGB bufB[STRAND_LEDS];   // incoming animation during a fade

    Mode mode = RAIN;         // current (or outgoing) animation
    bool fading = false;
    uint16_t fadeFrame = 0;
    uint16_t lapsInMode = 0;  // completed hue laps since the current animation started
    uint16_t huePhase = 0;    // top byte = primary hue; starts at 0 so lap 1 is a full lap

    void updateMode(Mode m, uint8_t hue) {
        if (m == RAIN) rain.update(hue); else twinkle.update(hue);
    }
    void renderMode(Mode m, CRGB* out, uint8_t hue) {
        if (m == RAIN) rain.render(out, hue); else twinkle.render(out, hue);
    }

    void startFade() {
        Mode next = (mode == RAIN) ? TWINKLE : RAIN;
        if (next == RAIN) rain.reset(); else twinkle.reset();
        fading = true;
        fadeFrame = 0;
        lapsInMode = 0;
        Serial.printf("%s: %s -> %s\n", name, MODE_NAMES[mode], MODE_NAMES[next]);
    }
};
