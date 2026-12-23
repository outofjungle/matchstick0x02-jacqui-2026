#pragma once

#include <stdint.h>

// Animation lock / transition state machine (one per channel; all channels run in step).
//
//   STEADY        no crossfade running, unlocked. Laps are counted toward the next switch.
//   FADING        crossfade running, unlocked.
//   LOCK_PENDING  crossfade running, a lock was requested during it. D1 flashes and button
//                 presses are ignored until the crossfade ends, then the lock engages.
//   LOCKED        holding one animation. Never coexists with a running crossfade.
//
// Events:
//   PRESS      the animation button was pressed (it toggles the lock)
//   AUTO_DUE   the configured number of hue laps is up: time to switch animation
//   FADE_DONE  the running crossfade finished
//
// Transition table (anything not listed is ignored and leaves the state unchanged):
//
//   STEADY       --PRESS-->     LOCKED
//   STEADY       --AUTO_DUE-->  FADING        (action: START_FADE)
//   FADING       --PRESS-->     LOCK_PENDING
//   FADING       --FADE_DONE--> STEADY
//   LOCK_PENDING --FADE_DONE--> LOCKED
//   LOCKED       --PRESS-->     FADING        (action: START_FADE; unlocking always moves on)
//
// Pure logic with no hardware dependencies, so it is tested on the host.

namespace animfsm {

enum class State : uint8_t { STEADY, FADING, LOCK_PENDING, LOCKED };
enum class Event : uint8_t { PRESS, AUTO_DUE, FADE_DONE };
enum class Action : uint8_t { NONE, START_FADE };   // what the owner must do on this transition

struct Step { State next; Action action; };

constexpr Step step(State s, Event e) {
    switch (s) {
    case State::STEADY:
        if (e == Event::PRESS)    return { State::LOCKED, Action::NONE };
        if (e == Event::AUTO_DUE) return { State::FADING, Action::START_FADE };
        break;
    case State::FADING:
        if (e == Event::PRESS)     return { State::LOCK_PENDING, Action::NONE };
        if (e == Event::FADE_DONE) return { State::STEADY, Action::NONE };
        break;
    case State::LOCK_PENDING:
        if (e == Event::FADE_DONE) return { State::LOCKED, Action::NONE };
        break;
    case State::LOCKED:
        if (e == Event::PRESS)     return { State::FADING, Action::START_FADE };
        break;
    }
    return { s, Action::NONE };
}

constexpr bool isFading(State s) { return s == State::FADING || s == State::LOCK_PENDING; }
constexpr bool isLocked(State s) { return s == State::LOCKED; }

inline const char* name(State s) {
    switch (s) {
    case State::STEADY:       return "steady";
    case State::FADING:       return "fading";
    case State::LOCK_PENDING: return "lock pending";
    default:                  return "locked";
    }
}

// D1 (single-color LED): off, flashing, or solid on
constexpr uint32_t FLASH_HALF_PERIOD_MS = 125;   // 4 Hz

constexpr bool d1Lit(State s, uint32_t nowMs) {
    return s == State::LOCKED || (s == State::LOCK_PENDING && (nowMs / FLASH_HALF_PERIOD_MS) % 2 == 0);
}

// The whole table, pinned at compile time
static_assert(step(State::STEADY, Event::PRESS).next == State::LOCKED, "");
static_assert(step(State::STEADY, Event::AUTO_DUE).next == State::FADING, "");
static_assert(step(State::STEADY, Event::AUTO_DUE).action == Action::START_FADE, "");
static_assert(step(State::STEADY, Event::FADE_DONE).next == State::STEADY, "");
static_assert(step(State::FADING, Event::PRESS).next == State::LOCK_PENDING, "");
static_assert(step(State::FADING, Event::FADE_DONE).next == State::STEADY, "");
static_assert(step(State::FADING, Event::AUTO_DUE).next == State::FADING, "");
static_assert(step(State::LOCK_PENDING, Event::FADE_DONE).next == State::LOCKED, "");
static_assert(step(State::LOCK_PENDING, Event::PRESS).next == State::LOCK_PENDING, "presses are ignored while pending");
static_assert(step(State::LOCK_PENDING, Event::AUTO_DUE).next == State::LOCK_PENDING, "");
static_assert(step(State::LOCKED, Event::PRESS).next == State::FADING, "");
static_assert(step(State::LOCKED, Event::PRESS).action == Action::START_FADE, "");
static_assert(step(State::LOCKED, Event::AUTO_DUE).next == State::LOCKED, "no automatic switching while locked");
static_assert(step(State::LOCKED, Event::FADE_DONE).next == State::LOCKED, "");

}  // namespace animfsm
