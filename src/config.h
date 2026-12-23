#pragma once

#include <Arduino.h>

// Hardware shared by both environments: M5Stack Stamp Pico, four WS2812B channels, two buttons,
// the D1 LED and the onboard RGB LED.

constexpr uint8_t PIN_LED_CH1 = 26;
constexpr uint8_t PIN_LED_CH2 = 18;
constexpr uint8_t PIN_LED_CH3 = 19;
constexpr uint8_t PIN_LED_CH4 = 25;
constexpr uint8_t PIN_BUTTON_ANIM = 0;    // GPIO0 (SW1), active low: lock / unlock the animation
constexpr uint8_t PIN_BUTTON_HUE = 39;    // GPIO39, active low, input only: lock / unlock the hue
constexpr uint8_t PIN_RGB_LED = 27; // onboard RGB LED (1 pixel, GRB): shows channel 1's hue
constexpr uint8_t PIN_D1 = 22;    // D1, single-color LED (on/off only): lit while the animation is locked

constexpr int NUM_CHANNELS = 4;
