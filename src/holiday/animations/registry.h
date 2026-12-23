#pragma once

#include "animation.h"
#include "triadic_twinkle.h"
#include "triadic_rain.h"
#include "triadic_runner.h"
#include "triadic_flames.h"

// The list of animations: ids, names, how long each plays, and the order they loop in.
// To add an animation: write the class in this folder, then add a line to each of the four
// places marked below (the id, ANIM_INFO, ANIM_ORDER and AnimationSet).

// Hue laps an animation plays before the next one starts (override in platformio.ini)
#ifndef TWINKLE_LAPS
#define TWINKLE_LAPS 1
#endif
#ifndef RAIN_LAPS
#define RAIN_LAPS 1
#endif
#ifndef RUNNER_LAPS
#define RUNNER_LAPS 1
#endif
#ifndef FLAMES_LAPS
#define FLAMES_LAPS 1
#endif
static_assert(TWINKLE_LAPS >= 1 && RAIN_LAPS >= 1 && RUNNER_LAPS >= 1 && FLAMES_LAPS >= 1,
              "lap counts must be >= 1");

namespace holiday {

// 1. The id. Ids are FIXED: they are saved in flash with a lock and used by START_ANIM, so
//    never renumber; add new ones at the end. (The loop order is ANIM_ORDER, not the id order.)
enum AnimId : uint8_t { ANIM_TWINKLE, ANIM_RAIN, ANIM_RUNNER, ANIM_FLAMES, ANIM_COUNT };

struct AnimInfo { const char* name; uint16_t laps; };

// 2. Name and lap count, indexed by id
constexpr AnimInfo ANIM_INFO[ANIM_COUNT] = {
    { "twinkle", TWINKLE_LAPS },
    { "rain",    RAIN_LAPS },
    { "runner",  RUNNER_LAPS },
    { "flames",  FLAMES_LAPS },
};

// 3. The loop order. Must list every animation exactly once (checked below).
constexpr AnimId ANIM_ORDER[ANIM_COUNT] = { ANIM_FLAMES, ANIM_RUNNER, ANIM_RAIN, ANIM_TWINKLE };

constexpr bool animOrderIsValid() {
    for (int a = 0; a < ANIM_COUNT; a++) {
        int seen = 0;
        for (int i = 0; i < ANIM_COUNT; i++) if (ANIM_ORDER[i] == a) seen++;
        if (seen != 1) return false;
    }
    return true;
}
static_assert(animOrderIsValid(), "ANIM_ORDER must list every animation exactly once");

constexpr AnimId nextAnim(AnimId a) {
    for (int i = 0; i < ANIM_COUNT; i++)
        if (ANIM_ORDER[i] == a) return ANIM_ORDER[(i + 1) % ANIM_COUNT];
    return ANIM_ORDER[0];
}

inline const char* animName(uint8_t a) { return a < ANIM_COUNT ? ANIM_INFO[a].name : "?"; }

// 4. One instance of every animation (a channel owns one set), looked up by id. A missing
//    case is a compiler warning, so a new id can't be forgotten here.
class AnimationSet {
public:
    Animation& operator[](AnimId id) {
        switch (id) {
        case ANIM_TWINKLE: return twinkle;
        case ANIM_RAIN:    return rain;
        case ANIM_RUNNER:  return runner;
        case ANIM_FLAMES:  return flames;
        case ANIM_COUNT:   break;
        }
        return twinkle;   // not reachable for a valid id
    }

private:
    TriadicTwinkle twinkle;
    TriadicRain rain;
    TriadicRunner runner;
    TriadicFlames flames;
};

}  // namespace holiday
