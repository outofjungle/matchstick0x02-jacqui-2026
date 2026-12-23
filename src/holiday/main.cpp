#include <Arduino.h>
#include <FastLED.h>
#include "../config.h"
#include "channel.h"
#include "controls/breath.h"
#include "controls/button_fsm.h"
#include "controls/lock_store.h"

// Holiday 2026: four independent 100-LED strands cycling flames -> runner -> rain -> twinkle.
// Pins and color order come from config.h / platformio.ini. No HomeKit, no WiFi.
//
// Starting colors: CH1 random, CH2-CH4 within +/-30 deg of CH1 (analogous).
//
// Buttons (debounced by controls/button_fsm.h; each press toggles a lock):
//   SW1 (GPIO0)  animation lock, driven by the state machine in controls/anim_fsm.h:
//                  steady, press       -> locked (holds the current animation)
//                  during a crossfade, press -> lock pending: D1 flashes and presses are ignored
//                                        until the crossfade ends, then it locks
//                  locked, press       -> unlocks and always crossfades to the next animation,
//                                        so lock + unlock = "next animation"
//   GPIO39       hue lock. Locked = the colors stop drifting around the wheel. The animation
//                cycle keeps its own timing, and unlocking continues from the frozen colors.
// Both locks survive a power cycle (NVS, validated on boot; anything invalid means unlocked).
// The animation lock is saved when it actually takes effect, not when the button is pressed.
//
// Indicators:
//   D1 (GPIO22, single color): solid on = animation locked, flashing = lock pending, off = unlocked.
//   Onboard RGB LED (GPIO27): the current hue of channel 1. Breathing = hue unlocked
//   (colors drifting), solid = hue locked.

static constexpr int ANALOGOUS_SPREAD = 21;     // +/-30 deg on the 0-255 hue scale

static_assert(NUM_CHANNELS == (int)lockstate::HUE_SLOTS, "the lock record stores one hue per channel");

static Channel channels[NUM_CHANNELS];
static CRGB rgbLed[1];   // onboard RGB LED
static LockStore lockStore;

static animfsm::State animState() { return channels[0].animState(); }   // all channels run in step
static bool hueLocked() { return channels[0].isHueLocked(); }

static lockstate::State currentState() {
    lockstate::State s = {};
    s.animLocked = animfsm::isLocked(animState());   // a pending lock is not saved until it engages
    s.anim = channels[0].heldAnim();
    s.hueLocked = hueLocked();
    if (s.hueLocked)
        for (int i = 0; i < NUM_CHANNELS; i++) s.hue[i] = channels[i].currentHue();
    return s;
}

static bool persistedAnimLocked = false;   // what flash currently holds for the animation lock

// Save the animation lock when its state changes (it engages or releases).
static void persistAnimLockIfChanged() {
    bool locked = animfsm::isLocked(animState());
    if (locked == persistedAnimLocked) return;
    persistedAnimLocked = locked;
    lockStore.save(currentState());
    Serial.println(locked ? "Animation lock saved" : "Animation unlock saved");
}

static void onAnimPress() {
    animfsm::State before = animState();
    for (auto& c : channels) c.press();
    animfsm::State after = animState();
    if (after == before) Serial.printf("Animation button ignored (%s)\n", animfsm::name(before));
}

static void toggleHueLock() {
    if (!hueLocked()) {
        for (auto& c : channels) c.lockHue();
        Serial.println("Hue locked");
    } else {
        for (auto& c : channels) c.unlockHue();
        Serial.println("Hue unlocked: colors drift again");
    }
    lockStore.save(currentState());
}

static buttonfsm::Debounced animButton, hueButton;

static void pollButtons() {
    uint32_t now = millis();
    if (animButton.update(digitalRead(PIN_BUTTON_ANIM) == LOW, now)) onAnimPress();
    if (hueButton.update(digitalRead(PIN_BUTTON_HUE) == LOW, now))   toggleHueLock();
}

// Hue unlocked: the LED breathes (the colors are drifting). Hue locked: it stays solid.
static void updateRgbLed() {
    uint8_t value = hueLocked() ? breath::MAX_VALUE : breath::value(millis());
    rgbLed[0] = CHSV(channels[0].currentHue(), 255, value);
}

static void updateD1() {
    digitalWrite(PIN_D1, animfsm::d1Lit(animState(), millis()) ? HIGH : LOW);
}

void setup() {
    Serial.begin(115200);
    delay(500);
    pinMode(PIN_BUTTON_ANIM, INPUT_PULLUP);
    pinMode(PIN_BUTTON_HUE, INPUT_PULLUP);
    pinMode(PIN_D1, OUTPUT);
    digitalWrite(PIN_D1, LOW);

    FastLED.addLeds<WS2812B, PIN_LED_CH1, COLOR_ORDER>(channels[0].leds, holiday::N);
    FastLED.addLeds<WS2812B, PIN_LED_CH2, COLOR_ORDER>(channels[1].leds, holiday::N);
    FastLED.addLeds<WS2812B, PIN_LED_CH3, COLOR_ORDER>(channels[2].leds, holiday::N);
    FastLED.addLeds<WS2812B, PIN_LED_CH4, COLOR_ORDER>(channels[3].leds, holiday::N);
    FastLED.addLeds<SK6812, PIN_RGB_LED, GRB>(rgbLed, 1);
    FastLED.setBrightness(STRAND_BRIGHTNESS);
    FastLED.clear(true);

    randomSeed(esp_random());
    static const char* const NAMES[NUM_CHANNELS] = { "CH1", "CH2", "CH3", "CH4" };

    // Restore any saved locks. A locked animation starts on that animation, and locked hues start
    // on the saved colors. Otherwise: CH1 starts on a random hue and CH2-CH4 within an analogous
    // window (+/-30 deg) of it.
    lockstate::State saved = lockStore.load(holiday::ANIM_COUNT);
    uint8_t baseHue = (uint8_t)random(256);
    for (int i = 0; i < NUM_CHANNELS; i++) {
        uint8_t hue = baseHue;
        if (saved.hueLocked) hue = saved.hue[i];
        else if (i > 0)      hue = (uint8_t)(baseHue + (int)random(-ANALOGOUS_SPREAD, ANALOGOUS_SPREAD + 1));

        channels[i].begin(NAMES[i], hue, saved.animLocked ? saved.anim : START_ANIM);
        if (saved.animLocked) channels[i].restoreLocked();
        if (saved.hueLocked)  channels[i].lockHue();
    }
    persistedAnimLocked = saved.animLocked;
    if (saved.animLocked) Serial.printf("Restored animation lock on %s\n", holiday::animName(saved.anim));
    if (saved.hueLocked)  Serial.println("Restored hue lock");
    updateRgbLed();
    updateD1();

    Serial.println("=== Holiday 2026: 4x flames -> runner -> rain -> twinkle ===");
}

void loop() {
    pollButtons();
    updateD1();   // every pass, so the flash timing is not tied to the frame rate

    static uint32_t lastMs = millis();
    static uint32_t acc = 0;
    uint32_t now = millis();
    acc += now - lastMs;
    lastMs = now;

    if (acc >= holiday::FRAME_MS) {
        acc = (acc > 2 * holiday::FRAME_MS) ? 0 : acc - holiday::FRAME_MS;   // no burst catch-up after a stall
        for (auto& c : channels) c.frame();
        persistAnimLockIfChanged();
        updateRgbLed();
        FastLED.show();
    } else {
        delay(1);   // yield to the RTOS between frames instead of spinning
    }
}
