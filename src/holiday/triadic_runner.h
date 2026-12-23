#pragma once

#include "common.h"

// Triadic runner for a single strand, ported from homekit-matchstick-sputter
// (animation/runner/runner_base.h + triadic_runner.h).
//
// Base layer: MarkovBase around the primary hue.
// Runner layer: soft blobs (Gaussian-blended, RUNNER_LENGTH LEDs long) travel from
//   LED 0 to the end of the strand. Each picks one of three triadic hues.

class TriadicRunner {
public:
    static constexpr uint8_t RUNNER_LENGTH = 30;      // LEDs per runner
    static constexpr float   GAUSSIAN_VARIANCE = 2.5f;
    static constexpr uint8_t MAX_RUNNERS = 2;         // sputter default on 200 LEDs; fits 100
    static constexpr uint8_t MAX_RUNNER_SLOTS = 3;
    static constexpr uint8_t RUNNER_SPEED = 3;        // LEDs per frame (60 LEDs/s at 20 fps)

    void begin() { reset(); }

    void reset() {
        base.reset();
        // Gaussian blend weights, peak (255) in the middle of the runner
        const float half = RUNNER_LENGTH / 2.0f;
        for (uint8_t i = 0; i < RUNNER_LENGTH; i++) {
            float x = i - half;
            float g = expf(-(x * x) / (2.0f * GAUSSIAN_VARIANCE));
            lut[i] = (uint8_t)constrain((int)(g * 255.0f + 0.5f), 0, 255);
        }
        for (auto& r : runners) { r.active = false; r.head = -RUNNER_LENGTH; }
        framesSinceSpawn = 0;
    }

    void update(uint8_t primary) {
        base.update();
        updateRunners(primary);
    }

    void render(CRGB* leds, uint8_t primary) const {
        using namespace holiday;
        for (uint16_t i = 0; i < N; i++) {
            CRGB baseColor = base.color(i, primary);
            CRGB out = baseColor;
            uint8_t best = 0;
            for (auto& r : runners) {
                if (!r.active) continue;
                int16_t tail = r.head - RUNNER_LENGTH + 1;
                if ((int16_t)i < tail || (int16_t)i > r.head) continue;
                uint8_t w = lut[(int16_t)i - tail];      // 0 .. RUNNER_LENGTH-1
                if (w > best) {
                    best = w;
                    out = blend(baseColor, CHSV(r.hue, r.sat, 255), w);
                }
            }
            leds[i] = out;
        }
    }

private:
    struct Runner {
        int16_t head;       // position of the leading LED (-RUNNER_LENGTH .. N+RUNNER_LENGTH)
        uint8_t hue, sat;
        bool active;
    };

    holiday::MarkovBase base;
    Runner runners[MAX_RUNNER_SLOTS] = {};
    uint8_t lut[RUNNER_LENGTH] = {};
    uint32_t framesSinceSpawn = 0;

    void updateRunners(uint8_t primary) {
        using namespace holiday;
        int active = 0;
        bool startClear = true;                     // no runner still overlapping LED 0
        for (auto& r : runners) {
            if (!r.active) continue;
            r.head += RUNNER_SPEED;
            if (r.head >= (int16_t)(N + RUNNER_LENGTH)) { r.active = false; continue; }
            active++;
            if (r.head < RUNNER_LENGTH) startClear = false;
        }

        if (!startClear) { framesSinceSpawn = 0; return; }
        framesSinceSpawn++;
        if (active >= MAX_RUNNERS) return;

        int interval = max(1, (N + RUNNER_LENGTH) / (MAX_RUNNERS * RUNNER_SPEED));   // frames between spawns
        int chance = min<int>((framesSinceSpawn * 100) / interval, 100);
        if (random(100) >= chance) return;

        for (auto& r : runners) {
            if (r.active) continue;
            r.head = 0;
            pickTriadicColor(primary, r.hue, r.sat);
            r.active = true;
            framesSinceSpawn = 0;
            return;
        }
    }
};
