#pragma once

#include "animation.h"
#include "common.h"

// Flames: candle-light shimmer with flames that burn through a local fuel supply.
//
// Fuel: one value per LED, 0 (burnt) .. 1 (full).
// Flame: a point x with heat h (0..1). Its footprint is a Gaussian of radius RADIUS (n).
//   - burning: each frame fuel[i] -= BURN * h * W(i - x), so the center burns fastest
//   - heat climbs at a per-flame rate to a peak capped by the fuel available when it started
//     (so a flame on burnt ground peaks low), holds it, tapers as the fuel under it runs
//     low, then fizzles. The low-high-low lifecycle comes from the fuel, not a timer.
//   - whiteness: saturation drops and value rises with c[i] = max over flames of h * W
//   - once the available fuel is nearly gone the flame dies; the Gaussian burn has left the
//     middle darkest and the edges barely alive.
// Shimmer: candle flicker (value and saturation random walks, per-frame jitter, sudden dips,
//   plus a slow smooth flicker), dimmed by the local fuel. The flicker gets more erratic as the
//   local flame heat rises. Fuel refills after a cool-off, bringing shimmer back.
// Spreading: a flame sparks with probability SPARK_MAX * h^2 (so low-high-low over its life).
//   A target is picked at distance ~2n (Gaussian), weighted by the target's available fuel;
//   the child's peak is capped by that fuel. At least MIN_FLAMES flames are kept alive.
// The hue is supplied by the caller each frame (it drifts around the wheel).

class TriadicFlames final : public Animation {
public:
    static constexpr int   RADIUS = 8;                       // n: flame footprint radius, in LEDs
    static constexpr float SIGMA = RADIUS / 2.0f;            // footprint Gaussian width
    static constexpr int   REACH = 3 * RADIUS;               // furthest spark target
    static constexpr float PROP_CENTER = 2.0f * RADIUS;      // sparks land most often here
    static constexpr float PROP_SIGMA = 0.4f * RADIUS;
    static constexpr uint8_t MIN_FLAMES = 3;                 // spawn new flames below this
    static constexpr uint8_t MAX_FLAMES = MIN_FLAMES + 3;    // slot count

    static constexpr float BURN = 0.016f;                    // fuel/frame at full heat, center
    static constexpr float END_FUEL = 0.15f;                 // flame dies below this available fuel
    static constexpr float KNEE_FUEL = 0.45f;                // heat tapers off between here and END_FUEL
    static constexpr float TAPER_FLOOR = 0.25f;              // ...but never below this share of peak, so the fuel always runs out
    static constexpr uint16_t MAX_AGE = 400;                 // 20 s safety cap
    static constexpr float FALL = 0.03f, FALL_DYING = 0.06f; // heat decay per frame
    static constexpr float SPARK_MAX = 0.03f;                // per-frame spark chance at h = 1
    static constexpr float MIN_CHILD = 0.15f;                // drop sparks whose peak would be below this
    static constexpr float SPAWN_FUEL = 0.6f;                // min available fuel for a new flame
    static constexpr int   SPAWN_PCT = 30;                   // per-frame chance to start one when short
    static constexpr float REFILL = 0.015f;                  // fuel/frame once cooled off (~3 s to full)
    static constexpr uint8_t COOL_FRAMES = 30;               // 1.5 s without flame before refilling
    static constexpr float COVER_EPS = 0.03f;                // flame level that counts as "covered"
    static constexpr float EMBER = 0.12f;                    // shimmer brightness with no fuel left

    // Flicker: each is "at rest" + extra at full local heat
    static constexpr int   STEP_BASE = 8,  STEP_HEAT = 18;   // value random-walk step per frame
    static constexpr int   KEEP_BASE = 50, KEEP_HEAT = 25;   // % chance to keep walking the same way (momentum)
    static constexpr float JITTER_BASE = 0.10f, JITTER_HEAT = 0.18f;   // per-frame brightness jitter (fraction)
    static constexpr float DIP_BASE = 0.004f, DIP_HEAT = 0.012f;        // per-frame chance of a sudden dip
    static constexpr float DIP_DEPTH = 0.7f;                // deepest dip, as a fraction of brightness

    struct Flame {
        int16_t x;
        float h;        // heat 0..1
        float cap;      // peak heat: fuel available at the start, times a per-flame scale
        float rise;     // heat gained per frame
        uint16_t age;
        bool active;
        bool dying;
    };

    void reset() override {
        using namespace holiday;
        for (int d = 0; d <= RADIUS; d++) wlut[d] = expf(-(float)(d * d) / (2.0f * SIGMA * SIGMA));
        for (int d = 0; d <= REACH; d++) {
            float z = d - PROP_CENTER;
            wprop[d] = (d <= RADIUS) ? 0.0f : expf(-(z * z) / (2.0f * PROP_SIGMA * PROP_SIGMA));
        }
        for (uint16_t i = 0; i < N; i++) {
            fuel[i] = 1.0f;
            heat[i] = 0.0f;
            cool[i] = 0;
            walkV[i] = random(256);  dirV[i] = random(3) - 1;
            walkS[i] = random(256);  dirS[i] = random(3) - 1;
            jitter[i] = 0;
            dip[i] = 0;
        }
        for (auto& f : flames_) f.active = false;
        phase1 = phase2 = 0.0f;
    }

    void update(uint8_t /*primary: flames take their color from the render call*/) override {
        using namespace holiday;
        phase1 += 0.21f; if (phase1 > TWO_PI_F) phase1 -= TWO_PI_F;
        phase2 += 0.13f; if (phase2 > TWO_PI_F) phase2 -= TWO_PI_F;

        // Heat, burning, death
        for (auto& f : flames_) {
            if (!f.active) continue;
            float a = available(f.x);
            f.age++;
            if (!f.dying && (a < END_FUEL || f.age > MAX_AGE)) f.dying = true;
            float target = f.dying ? 0.0f : f.cap * (TAPER_FLOOR + (1.0f - TAPER_FLOOR) * taper(a));
            if (f.h < target) f.h = fminf(target, f.h + f.rise);
            else              f.h = fmaxf(target, f.h - (f.dying ? FALL_DYING : FALL));
            for (int d = -RADIUS; d <= RADIUS; d++) {
                int i = f.x + d;
                if (i < 0 || i >= (int)N) continue;
                fuel[i] = fmaxf(0.0f, fuel[i] - BURN * f.h * wlut[abs(d)]);
            }
            if (f.dying && f.h < 0.02f) f.active = false;
        }

        // Flame level per LED
        for (uint16_t i = 0; i < N; i++) heat[i] = 0.0f;
        for (auto& f : flames_) {
            if (!f.active) continue;
            for (int d = -RADIUS; d <= RADIUS; d++) {
                int i = f.x + d;
                if (i < 0 || i >= (int)N) continue;
                heat[i] = fmaxf(heat[i], f.h * wlut[abs(d)]);
            }
        }

        // Shimmer: the hotter the LED, the bigger and more random the flicker
        for (uint16_t i = 0; i < N; i++) {
            float c = clamp01(heat[i]);
            int keep = KEEP_BASE - (int)(KEEP_HEAT * c);
            walkV[i] = walk(walkV[i], dirV[i], STEP_BASE + (int)(STEP_HEAT * c), keep);
            walkS[i] = walk(walkS[i], dirS[i], 3 + (int)(8 * c), keep);
            jitter[i] = (int8_t)random(-100, 101);
            if (dip[i] > 0)
                dip[i] = (uint8_t)(dip[i] * 3 / 4);                              // dips recover in ~1 s
            else if (random(10000) < (long)((DIP_BASE + DIP_HEAT * c) * 10000.0f))
                dip[i] = (uint8_t)random(90, 201);
        }

        // Cool-off, then refill
        for (uint16_t i = 0; i < N; i++) {
            if (heat[i] > COVER_EPS)  cool[i] = COOL_FRAMES;
            else if (cool[i] > 0)     cool[i]--;
            else if (fuel[i] < 1.0f)  fuel[i] = fminf(1.0f, fuel[i] + REFILL);
        }

        // Propagation, then keep at least MIN_FLAMES alive
        for (auto& f : flames_) {
            if (!f.active) continue;
            if (random(10000) < (long)(SPARK_MAX * f.h * f.h * 10000.0f)) spark(f);
        }
        if (activeCount() < MIN_FLAMES && random(100) < SPAWN_PCT) spawnInFuel();
    }

    void render(CRGB* leds, uint8_t primary) const override {
        using namespace holiday;
        for (uint16_t i = 0; i < N; i++) {
            // Smooth, slow flicker that travels along the strip
            float g = 0.5f + 0.25f * sinf(phase1 + i * 0.35f) + 0.25f * sinf(phase2 - i * 0.17f);
            float x = 0.6f * (walkV[i] / 255.0f) + 0.4f * g;
            float shimmer = 45.0f + 115.0f * clamp01(x);
            float v0 = shimmer * (EMBER + (1.0f - EMBER) * fuel[i]);
            float s0 = 190.0f + 65.0f * (walkS[i] / 255.0f);

            float c = clamp01(heat[i]);
            float sat = s0 * (1.0f - 0.88f * c);          // whiter as it gets hotter
            float val = v0 + (255.0f - v0) * c;
            val *= 1.0f + (JITTER_BASE + JITTER_HEAT * c) * (jitter[i] / 100.0f);   // erratic flutter
            val *= 1.0f - DIP_DEPTH * (dip[i] / 255.0f);                             // sudden dips
            leds[i] = CHSV(primary, (uint8_t)clamp255(sat), (uint8_t)clamp255(val));
        }
    }

    // Read-only views, used by the host simulation
    uint8_t activeCount() const {
        uint8_t n = 0;
        for (auto& f : flames_) if (f.active) n++;
        return n;
    }
    const Flame* flames() const { return flames_; }
    float fuelAt(uint16_t i) const { return fuel[i]; }
    float heatAt(uint16_t i) const { return heat[i]; }

private:
    static constexpr float TWO_PI_F = 6.2831853f;

    float   fuel[holiday::N];
    float   heat[holiday::N];
    uint8_t cool[holiday::N];
    uint8_t walkV[holiday::N], walkS[holiday::N];
    int8_t  dirV[holiday::N], dirS[holiday::N];
    int8_t  jitter[holiday::N];     // this frame's flutter, -100..100
    uint8_t dip[holiday::N];        // current sudden-dip strength, decays to 0
    float   wlut[RADIUS + 1];
    float   wprop[REACH + 1];
    float   phase1 = 0.0f, phase2 = 0.0f;
    Flame   flames_[MAX_FLAMES] = {};

    static float clamp01(float v)  { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
    static float clamp255(float v) { return v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v); }

    // Momentum random walk in 0..255 (same transition rule as the other base layers)
    // keep = % chance of carrying on in the same direction; a lower keep is more erratic
    static uint8_t walk(uint8_t v, int8_t& dir, int stepSize, int keep) {
        int roll = random(100);
        if (dir == 0)         dir = roll < 33 ? -1 : (roll < 67 ? 0 : 1);
        else if (roll >= keep) dir = (roll < keep + 20) ? 0 : -dir;
        int nv = (int)v + dir * stepSize;
        if (nv <= 0)   { nv = 0;   dir = 1; }
        if (nv >= 255) { nv = 255; dir = -1; }
        return (uint8_t)nv;
    }

    // 1 while there is plenty of fuel, easing to 0 as it runs out
    static float taper(float a) {
        float t = clamp01((a - END_FUEL) / (KNEE_FUEL - END_FUEL));
        return t * t * (3.0f - 2.0f * t);
    }

    // Weighted mean fuel under a flame footprint centered on x (clipped at the strand ends)
    float available(int x) const {
        float sum = 0.0f, wsum = 0.0f;
        for (int d = -RADIUS; d <= RADIUS; d++) {
            int i = x + d;
            if (i < 0 || i >= (int)holiday::N) continue;
            float w = wlut[abs(d)];
            sum += w * fuel[i];
            wsum += w;
        }
        return wsum > 0.0f ? sum / wsum : 0.0f;
    }

    bool nearFlame(int x, int dist) const {
        for (auto& f : flames_)
            if (f.active && abs(f.x - x) < dist) return true;
        return false;
    }

    bool addFlame(int x) {
        for (auto& f : flames_) {
            if (f.active) continue;
            f.x = (int16_t)x;
            f.h = 0.0f;
            f.cap = clamp01(available(x) * (0.8f + 0.2f * (random(1000) / 1000.0f)));   // staggers the peaks
            f.rise = 0.02f + 0.02f * (random(1000) / 1000.0f);  // staggers the ramp (1.25-2.5 s)
            f.age = 0;
            f.dying = false;
            f.active = true;
            return true;
        }
        return false;
    }

    // Chance of landing on j when flame f sparks: distance curve * target's available fuel
    float sparkWeight(const Flame& f, int j) const {
        int d = abs(j - f.x);
        if (d > REACH) return 0.0f;
        return wprop[d] * available(j);
    }

    void spark(const Flame& f) {
        using namespace holiday;
        int lo = max(0, f.x - REACH), hi = min((int)N - 1, f.x + REACH);
        float total = 0.0f;
        for (int j = lo; j <= hi; j++) total += sparkWeight(f, j);
        if (total <= 0.0f) return;

        float r = (random(10000) / 10000.0f) * total;
        for (int j = lo; j <= hi; j++) {
            float w = sparkWeight(f, j);
            if (w <= 0.0f) continue;
            r -= w;
            if (r > 0.0f) continue;
            // The child is capped by its fuel, so a flame on burnt ground stays weak.
            // Skip ones that would barely glow, and spots already holding a flame.
            if (available(j) < MIN_CHILD || nearFlame(j, 3)) return;
            addFlame(j);
            return;
        }
    }

    // Start a flame where there is plenty of fuel under the whole footprint
    void spawnInFuel() {
        using namespace holiday;
        float total = 0.0f;
        for (int x = 0; x < (int)N; x++) total += spawnWeight(x);
        if (total <= 0.0f) return;

        float r = (random(10000) / 10000.0f) * total;
        for (int x = 0; x < (int)N; x++) {
            float w = spawnWeight(x);
            if (w <= 0.0f) continue;
            r -= w;
            if (r > 0.0f) continue;
            addFlame(x);
            return;
        }
    }

    float spawnWeight(int x) const {
        if (nearFlame(x, RADIUS)) return 0.0f;
        float a = available(x);
        return a < SPAWN_FUEL ? 0.0f : a * a;
    }
};
