# Matchstick 0x02: Jacqui 2026

Holiday lights on the same controller as `homekit-matchstick-sputter` (M5Stack Stamp Pico):
four channels of 200 WS2812B LEDs on GPIO 26 / 18 / 19 / 25. The animation is ported from
`matchstick0x03-holidays-2026`. No HomeKit or WiFi.

## Step 1: check the color order

    make flash-colortest

The first 100 LEDs of every channel light up RED, sent as `COLOR_ORDER` (default `GRB`, as in the
sputter project). If they look red, the order is right. Press the button (GPIO0) or any serial key
for GREEN, then BLUE. If a color is wrong, fix `COLOR_ORDER` in `platformio.ini` (table in
`src/colortest/main.cpp`).

## Step 2: animation

    make flash-holiday

Triadic rain and twinkle share one primary hue that drifts around the color wheel (one lap per
`HUE_CYCLE_MS`); the other two colors stay 120 and 240 degrees away. Each channel runs `RAIN_LAPS`
laps of rain, crossfades (`FADE_MS`) to twinkle for `TWINKLE_LAPS` laps, and repeats.
Button tap (GPIO0) switches every channel to the other animation.

## Settings (`platformio.ini`)

| Flag | Default | Meaning |
|------|---------|---------|
| `COLOR_ORDER` | `GRB` | LED color order from step 1 |
| `STRAND_LEDS` | `200` | LEDs per channel |
| `STRAND_BRIGHTNESS` | `128` | global FastLED brightness (0-255) |
| `HUE_CYCLE_MS` | `60000` | time for the primary hue to go once around the wheel |
| `RAIN_LAPS` / `TWINKLE_LAPS` | `3` / `3` | hue laps before switching animation |
| `FADE_MS` | `30000` | crossfade length between animations |

## License

MIT
