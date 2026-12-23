#pragma once

#include "animations/registry.h"
#include "controls/anim_fsm.h"
#include "constants.h"
#include "crossfade.h"
#include "hue_clock.h"

// One independent strand: its own LED buffer, animations, hue clock and crossfade. It plays the
// animations in ANIM_ORDER (registry.h); each plays for a number of hue laps, then fades to the next.
// The lock / crossfade logic is the state machine in controls/anim_fsm.h.

#ifndef HOLD_ANIM
#define HOLD_ANIM 0             // 1 = never switch automatically (a button press still does)
#endif
#ifndef START_ANIM
#define START_ANIM 3            // animation to start on, by id (registry.h): the first in ANIM_ORDER
#endif
static_assert(START_ANIM >= 0 && START_ANIM < holiday::ANIM_COUNT, "START_ANIM out of range");

class Channel {
public:
    CRGB leds[holiday::N];   // output buffer, handed to FastLED

    // startAnim: the animation to begin on (out-of-range falls back to START_ANIM)
    void begin(const char* channelName, uint8_t startHue, uint8_t startAnim = START_ANIM) {
        name = channelName;
        clock.begin(startHue);
        anim = (holiday::AnimId)(startAnim < holiday::ANIM_COUNT ? startAnim : START_ANIM);
        Serial.printf("%s: starting hue offset %u\n", name, startHue);
        for (uint8_t id = 0; id < holiday::ANIM_COUNT; id++) animations[(holiday::AnimId)id].reset();
    }

    // Animation lock / transition state machine (see controls/anim_fsm.h for the table).
    animfsm::State animState() const { return state; }

    // The animation button was pressed: toggles the lock (or queues it during a crossfade).
    void press() { apply(animfsm::Event::PRESS); }

    // Start out locked on the current animation, e.g. a lock restored from flash at boot.
    void restoreLocked() { state = animfsm::State::LOCKED; }

    // The animation this channel is on, or is crossfading into (what a lock would hold).
    uint8_t heldAnim() const { return animfsm::isFading(state) ? holiday::nextAnim(anim) : anim; }

    // Hue lock: freeze the displayed hue. The hue clock keeps running underneath (it also times
    // the animation cycle), and unlocking continues from the frozen hue without a jump.
    void lockHue()   { clock.lock(); }
    void unlockHue() { clock.unlock(); }
    bool isHueLocked() const { return clock.isLocked(); }

    // The channel's primary hue (0-255) as displayed now.
    uint8_t currentHue() const { return clock.hue(); }

    // Render one frame into `leds` (caller runs FastLED.show()).
    void frame() {
        const uint8_t hue = clock.hue();
        const bool fading = animfsm::isFading(state);
        const holiday::AnimId next = holiday::nextAnim(anim);

        animations[anim].update(hue);
        if (fading) animations[next].update(hue);

        if (!fading) {
            animations[anim].render(leds, hue);
        } else {
            animations[anim].render(bufOut, hue);
            animations[next].render(bufIn, hue);
            const uint8_t mix = fade.mix();
            for (uint16_t i = 0; i < holiday::N; i++) leds[i] = blend(bufOut[i], bufIn[i], mix);

            if (fade.advance()) {
                anim = next;
                apply(animfsm::Event::FADE_DONE);
            }
        }

        // A lap of the hue wheel is the animation timer; laps only count while steady.
        if (clock.advance() && state == animfsm::State::STEADY) {
            lapsInAnim++;
            const uint16_t lapsWanted = holiday::ANIM_INFO[anim].laps;
            Serial.printf("%s: lap %u/%u of %s\n", name, lapsInAnim, lapsWanted, holiday::animName(anim));
            if (!HOLD_ANIM && lapsInAnim >= lapsWanted) apply(animfsm::Event::AUTO_DUE);
        }
    }

private:
    const char* name = "";
    holiday::AnimationSet animations;
    CRGB bufOut[holiday::N];   // outgoing animation during a crossfade
    CRGB bufIn[holiday::N];    // incoming animation during a crossfade

    holiday::AnimId anim = (holiday::AnimId)START_ANIM;   // current (or outgoing) animation
    animfsm::State state = animfsm::State::STEADY;        // lock / crossfade state machine
    HueClock clock;
    Crossfade fade;
    uint16_t lapsInAnim = 0;   // completed hue laps since the current animation started

    // Feed an event to the state machine and carry out its action.
    void apply(animfsm::Event e) {
        animfsm::Step st = animfsm::step(state, e);
        if (st.next != state)
            Serial.printf("%s: animation %s -> %s\n", name, animfsm::name(state), animfsm::name(st.next));
        state = st.next;
        if (st.action == animfsm::Action::START_FADE) startFade();
    }

    // Begin the crossfade to the next animation (the state machine has already moved to FADING).
    void startFade() {
        const holiday::AnimId next = holiday::nextAnim(anim);
        animations[next].reset();
        fade.start();
        lapsInAnim = 0;
        Serial.printf("%s: %s -> %s\n", name, holiday::animName(anim), holiday::animName(next));
    }
};
