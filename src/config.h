#pragma once

#include <Arduino.h>

// Hardware shared by both environments. Same controller as homekit-matchstick-sputter
// (M5Stack Stamp Pico), minus the status LEDs and HomeKit.

constexpr uint8_t PIN_LED_CH1 = 26;
constexpr uint8_t PIN_LED_CH2 = 18;
constexpr uint8_t PIN_LED_CH3 = 19;
constexpr uint8_t PIN_LED_CH4 = 25;
constexpr uint8_t PIN_BUTTON_ANIM = 0;   // GPIO0, active low

constexpr int NUM_CHANNELS = 4;
