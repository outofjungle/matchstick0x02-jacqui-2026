#pragma once

#include "common.h"
#include "triadic_twinkle.h"
#include "triadic_rain.h"
#include "triadic_runner.h"

// One independent strand: its own LED buffer, animations, hue clock, lap counter and
// crossfade. The strand cycles twinkle -> rain -> runner -> twinkle ... Overridable from platformio.ini.

#ifndef HUE_CYCLE_MS
#define HUE_CYCLE_MS 60000      // one lap of the wheel (1 min)
#endif
#ifndef FADE_MS
#define FADE_MS 30000           // crossfade between animations (30 s)
#endif
#ifndef TWINKLE_LAPS
#define TWINKLE_LAPS 1
#endif
#ifndef RAIN_LAPS
#define RAIN_LAPS 1
#endif
#ifndef RUNNER_LAPS
#define RUNNER_LAPS 1
#endif
static_assert(RAIN_LAPS >= 1 && TWINKLE_LAPS >= 1 && RUNNER_LAPS >= 1, "lap counts must be >= 1");

class Channel {
public:
    CRGB leds[STRAND_LEDS];   // output buffer, handed to FastLED

    void begin(const char* channelName, uint8_t startHue) {
        name = channelName;
        hueOffset = startHue;   // starting color; the hue clock itself stays in step
        Serial.printf("%s: starting hue offset %u\n", name, hueOffset);
        twinkle.begin();
        rain.begin();
        runner.begin();
    }

    // True when a button tap can switch this channel's animation.
    bool canToggle() const { return !fading; }

    void toggleAnimation() { startFade(); }

    // Render one frame into `leds` (caller runs FastLED.show()).
    void frame() {
        uint8_t hue = (huePhase >> 8) + hueOffset;
        Mode next = nextMode(mode);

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
            uint16_t lapsWanted = LAPS[mode];
            Serial.printf("%s: lap %u/%u of %s\n", name, lapsInMode, lapsWanted, MODE_NAMES[mode]);
            if (lapsInMode >= lapsWanted) startFade();
        }
    }

private:
    enum Mode : uint8_t { TWINKLE, RAIN, RUNNER, MODE_COUNT };
    static constexpr const char* MODE_NAMES[MODE_COUNT] = { "twinkle", "rain", "runner" };
    static constexpr uint16_t LAPS[MODE_COUNT] = { TWINKLE_LAPS, RAIN_LAPS, RUNNER_LAPS };

    static constexpr uint16_t HUE_STEP = (uint16_t)((65536UL * holiday::FRAME_MS) / HUE_CYCLE_MS);
    static constexpr uint16_t FADE_FRAMES = FADE_MS / holiday::FRAME_MS;

    // Guard the platformio.ini settings: FADE_FRAMES is a divisor, HUE_STEP must advance the clock.
    static_assert(FADE_MS >= (int)holiday::FRAME_MS && FADE_MS / (int)holiday::FRAME_MS <= 65535,
                  "FADE_MS must be between one frame and 65535 frames");
    static_assert(HUE_CYCLE_MS >= 1000 && HUE_CYCLE_MS <= 3000000,
                  "HUE_CYCLE_MS must keep HUE_STEP between 1 and 65535");

    static Mode nextMode(Mode m) { return (Mode)((m + 1) % MODE_COUNT); }

    const char* name = "";
    TriadicTwinkle twinkle;
    TriadicRain rain;
    TriadicRunner runner;
    CRGB bufA[STRAND_LEDS];   // outgoing animation during a fade
    CRGB bufB[STRAND_LEDS];   // incoming animation during a fade

    Mode mode = TWINKLE;      // current (or outgoing) animation; the show starts on twinkle
    bool fading = false;
    uint16_t fadeFrame = 0;
    uint16_t lapsInMode = 0;  // completed hue laps since the current animation started
    uint8_t hueOffset = 0;    // per-channel starting color
    uint16_t huePhase = 0;    // top byte = primary hue; starts at 0 so lap 1 is a full lap

    void updateMode(Mode m, uint8_t hue) {
        switch (m) {
        case TWINKLE: twinkle.update(hue); break;
        case RAIN:    rain.update(hue);    break;
        default:      runner.update(hue);  break;
        }
    }
    void renderMode(Mode m, CRGB* out, uint8_t hue) {
        switch (m) {
        case TWINKLE: twinkle.render(out, hue); break;
        case RAIN:    rain.render(out, hue);    break;
        default:      runner.render(out, hue);  break;
        }
    }

    void startFade() {
        Mode next = nextMode(mode);
        switch (next) {
        case TWINKLE: twinkle.reset(); break;
        case RAIN:    rain.reset();    break;
        default:      runner.reset();  break;
        }
        fading = true;
        fadeFrame = 0;
        lapsInMode = 0;
        Serial.printf("%s: %s -> %s\n", name, MODE_NAMES[mode], MODE_NAMES[next]);
    }
};
