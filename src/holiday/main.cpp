#include <Arduino.h>
#include <FastLED.h>
#include "../config.h"
#include "common.h"
#include "channel.h"

// Holiday 2026: four independent 100-LED strands, each running triadic rain <-> twinkle.
// Pins and color order come from config.h / platformio.ini. No HomeKit, no WiFi.
//
// Starting colors: CH1 random, CH2-CH4 within +/-30 deg of CH1 (analogous).
// Button (GPIO0): tap = crossfade every strand to the other animation.

static constexpr uint32_t TAP_MIN_MS = 50;      // debounce
static constexpr uint32_t TAP_MAX_MS = 2000;    // longer presses are ignored

static constexpr int ANALOGOUS_SPREAD = 21;     // +/-30 deg on the 0-255 hue scale

static Channel channels[NUM_CHANNELS];

static void pollButton() {
    static bool lastBtn = HIGH;
    static uint32_t pressMs = 0;

    bool btn = digitalRead(PIN_BUTTON_ANIM);
    uint32_t now = millis();

    if (lastBtn == HIGH && btn == LOW) pressMs = now;
    if (lastBtn == LOW && btn == HIGH) {
        uint32_t held = now - pressMs;
        if (held >= TAP_MIN_MS && held < TAP_MAX_MS) {
            for (auto& c : channels)
                if (c.canToggle()) c.toggleAnimation();
        }
    }
    lastBtn = btn;
}

void setup() {
    Serial.begin(115200);
    delay(500);
    pinMode(PIN_BUTTON_ANIM, INPUT_PULLUP);

    FastLED.addLeds<WS2812B, PIN_LED_CH1, COLOR_ORDER>(channels[0].leds, STRAND_LEDS);
    FastLED.addLeds<WS2812B, PIN_LED_CH2, COLOR_ORDER>(channels[1].leds, STRAND_LEDS);
    FastLED.addLeds<WS2812B, PIN_LED_CH3, COLOR_ORDER>(channels[2].leds, STRAND_LEDS);
    FastLED.addLeds<WS2812B, PIN_LED_CH4, COLOR_ORDER>(channels[3].leds, STRAND_LEDS);
    FastLED.setBrightness(STRAND_BRIGHTNESS);
    FastLED.clear(true);

    randomSeed(esp_random());
    static const char* const NAMES[NUM_CHANNELS] = { "CH1", "CH2", "CH3", "CH4" };
    // CH1 starts on a random hue; CH2-CH4 start within an analogous window (+/-30 deg) of it.
    uint8_t baseHue = (uint8_t)random(256);
    for (int i = 0; i < NUM_CHANNELS; i++) {
        int jitter = (i == 0) ? 0 : (int)random(-ANALOGOUS_SPREAD, ANALOGOUS_SPREAD + 1);
        channels[i].begin(NAMES[i], (uint8_t)(baseHue + jitter));
    }

    Serial.println("=== Holiday 2026: 4x triadic rain <-> twinkle ===");
}

void loop() {
    pollButton();

    static uint32_t lastMs = millis();
    static uint32_t acc = 0;
    uint32_t now = millis();
    acc += now - lastMs;
    lastMs = now;

    if (acc >= holiday::FRAME_MS) {
        acc = (acc > 2 * holiday::FRAME_MS) ? 0 : acc - holiday::FRAME_MS;   // no burst catch-up after a stall
        for (auto& c : channels) c.frame();
        FastLED.show();
    } else {
        delay(1);   // yield to the RTOS between frames instead of spinning
    }
}
