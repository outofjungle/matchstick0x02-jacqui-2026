#include <Arduino.h>
#include <FastLED.h>
#include "../config.h"

// Step 1: confirm the LED color order.
//
// The first TEST_LEDS LEDs of every channel are lit RED, sent through COLOR_ORDER
// (GRB, the order homekit-matchstick-sputter uses). If they look red, GRB is right.
// Press the button (GPIO0) or send any key over serial to try GREEN, then BLUE.
//
// If the colors are wrong, change COLOR_ORDER in platformio.ini:
//   RED step | GREEN step | BLUE step  =>  COLOR_ORDER
//   ---------+------------+-----------+--------------
//   red      | green      | blue       =>  GRB  (correct)
//   green    | red        | blue       =>  RGB
//   blue     | green      | red        =>  BGR
//   red      | blue       | green      =>  GBR
//   green    | blue       | red        =>  BRG
//   blue     | red        | green      =>  RBG

static constexpr uint16_t TEST_LEDS = (STRAND_LEDS < 100) ? STRAND_LEDS : 100;   // never past the buffer

static CRGB leds[NUM_CHANNELS][STRAND_LEDS];

struct Step { CRGB color; const char* name; };
static const Step STEPS[] = {
    { CRGB::Red,   "RED"   },
    { CRGB::Green, "GREEN" },
    { CRGB::Blue,  "BLUE"  },
};
static constexpr int NUM_STEPS = sizeof(STEPS) / sizeof(STEPS[0]);
static int stepIdx = 0;

static void apply() {
    for (auto& strand : leds) {
        fill_solid(strand, STRAND_LEDS, CRGB::Black);
        fill_solid(strand, TEST_LEDS, STEPS[stepIdx].color);
    }
    FastLED.show();
    Serial.printf("Step %d/%d: first %u LEDs of each channel set to %s. Is that the color you see?\n",
                  stepIdx + 1, NUM_STEPS, (unsigned)TEST_LEDS, STEPS[stepIdx].name);
}

void setup() {
    Serial.begin(115200);
    delay(500);
    pinMode(PIN_BUTTON_ANIM, INPUT_PULLUP);

    FastLED.addLeds<WS2812B, PIN_LED_CH1, COLOR_ORDER>(leds[0], STRAND_LEDS);
    FastLED.addLeds<WS2812B, PIN_LED_CH2, COLOR_ORDER>(leds[1], STRAND_LEDS);
    FastLED.addLeds<WS2812B, PIN_LED_CH3, COLOR_ORDER>(leds[2], STRAND_LEDS);
    FastLED.addLeds<WS2812B, PIN_LED_CH4, COLOR_ORDER>(leds[3], STRAND_LEDS);
    FastLED.setBrightness(STRAND_BRIGHTNESS);

    Serial.println("=== Color order test ===");
    Serial.println("Press the button (GPIO0) or any serial key to advance RED -> GREEN -> BLUE.");
    apply();
}

void loop() {
    static bool lastBtn = HIGH;
    static uint32_t pressMs = 0;

    bool btn = digitalRead(PIN_BUTTON_ANIM);
    if (lastBtn == HIGH && btn == LOW) pressMs = millis();

    bool advance = (lastBtn == LOW && btn == HIGH && (millis() - pressMs) >= 50);
    if (Serial.available()) {
        while (Serial.available()) Serial.read();
        advance = true;
    }
    lastBtn = btn;

    if (advance) {
        stepIdx = (stepIdx + 1) % NUM_STEPS;
        apply();
    }
}
