#pragma once

#include <stdint.h>

// Debounced button: reports one event per press, as soon as the press is confirmed.
//
//   UP             idle, button released
//   PRESS_CAND     saw the button go down; it must stay down for DEBOUNCE_MS to count
//   DOWN           confirmed press (the event fired when entering this state); waiting for release
//   RELEASE_CAND   saw the button come up; it must stay up for DEBOUNCE_MS to re-arm
//
//   UP           --down-->                   PRESS_CAND
//   PRESS_CAND   --up (a bounce)-->          UP
//   PRESS_CAND   --down for DEBOUNCE_MS-->   DOWN          (emit the press event)
//   DOWN         --up-->                     RELEASE_CAND
//   RELEASE_CAND --down (a bounce)-->        DOWN
//   RELEASE_CAND --up for DEBOUNCE_MS-->     UP
//
// A button already held when the first sample is taken (e.g. held during power-up) starts in
// DOWN without firing, so it has to be released and pressed again. Holding never repeats.
// Times use unsigned subtraction, so a millis() rollover is harmless.
// Pure logic with no hardware dependencies, so it is tested on the host.

namespace buttonfsm {

class Debounced {
public:
    enum class State : uint8_t { UP, PRESS_CAND, DOWN, RELEASE_CAND };

    static constexpr uint32_t DEBOUNCE_MS = 30;

    // `down` = the button is pressed right now. Returns true exactly once per confirmed press.
    bool update(bool down, uint32_t now) {
        if (first) {
            first = false;
            state_ = down ? State::DOWN : State::UP;
            return false;
        }
        switch (state_) {
        case State::UP:
            if (down) { state_ = State::PRESS_CAND; since = now; }
            break;
        case State::PRESS_CAND:
            if (!down) state_ = State::UP;
            else if (now - since >= DEBOUNCE_MS) { state_ = State::DOWN; return true; }
            break;
        case State::DOWN:
            if (!down) { state_ = State::RELEASE_CAND; since = now; }
            break;
        case State::RELEASE_CAND:
            if (down) state_ = State::DOWN;
            else if (now - since >= DEBOUNCE_MS) state_ = State::UP;
            break;
        }
        return false;
    }

    State state() const { return state_; }

private:
    State state_ = State::UP;
    uint32_t since = 0;
    bool first = true;
};

}  // namespace buttonfsm
