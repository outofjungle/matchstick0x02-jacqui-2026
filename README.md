# Matchstick 0x02: Jacqui 2026

Holiday lights on an M5Stack Stamp Pico: four channels of 100 WS2812B LEDs on
GPIO 26 / 18 / 19 / 25. No HomeKit or WiFi.

## Hardware

- **Controller:** M5Stack Stamp Pico (ESP32-PICO-D4). PlatformIO board `pico32`, Arduino framework.
- **LEDs:** 4 strands of 100 WS2812B pixels (5 V, one data line each), color order GRB.
- **Brightness:** capped at 128/255 (`STRAND_BRIGHTNESS`) to limit power draw.

| Function | GPIO | Notes |
|----------|------|-------|
| Channel 1 data | 26 | WS2812B strand 1 |
| Channel 2 data | 18 | WS2812B strand 2 |
| Channel 3 data | 19 | WS2812B strand 3 |
| Channel 4 data | 25 | WS2812B strand 4 |
| Animation button | 0 | active low, internal pull-up; tap = next animation |
| USB serial | - | 115200 baud, log output and the color test's advance key |

Pins are defined in `src/config.h`.

- GPIO0 is a boot-strapping pin: don't hold the button while the board powers up or resets, or it
  enters the bootloader. Hold it on purpose to flash a board that won't connect.
- Power: 100 pixels draw up to about 6 A each at full white, so 4 strands can draw up to about 24 A.
  At brightness 128 the animations stay well below that, but size the 5 V supply for the worst case
  and share ground between the supply and the controller.

## Step 1: check the color order

    make flash-colortest

The first 100 LEDs of every channel light up RED, sent as `COLOR_ORDER` (default `GRB`). If they look red, the order is right. Press the button (GPIO0) or any serial key
for GREEN, then BLUE. If a color is wrong, fix `COLOR_ORDER` in `platformio.ini` (table in
`src/colortest/main.cpp`).

## Step 2: animation

    make flash-holiday

Three triadic animations share one primary hue that drifts around the color wheel (one lap per
`HUE_CYCLE_MS`); the other two colors stay 120 and 240 degrees away.

- **Twinkle**: LEDs flash out and back in, in the three colors.
- **Rain**: soft raindrops fade in and out over a slowly shimmering base.
- **Runner**: soft 30-LED blobs travel along the strand.

Each channel starts on twinkle, runs `TWINKLE_LAPS` laps, crossfades (`FADE_MS`) to rain for
`RAIN_LAPS` laps, then to runner for `RUNNER_LAPS` laps, then back to twinkle, and repeats.
Starting colors: channel 1 is random, channels 2-4 start within +/-30 degrees of it (analogous).
Button tap (GPIO0) crossfades every channel to the next animation.

## Settings (`platformio.ini`)

| Flag | Default | Meaning |
|------|---------|---------|
| `COLOR_ORDER` | `GRB` | LED color order from step 1 |
| `STRAND_LEDS` | `100` | LEDs per channel |
| `STRAND_BRIGHTNESS` | `128` | global FastLED brightness (0-255) |
| `HUE_CYCLE_MS` | `60000` | time for the primary hue to go once around the wheel |
| `TWINKLE_LAPS` / `RAIN_LAPS` / `RUNNER_LAPS` | `3` each | hue laps before moving to the next animation |
| `FADE_MS` | `30000` | crossfade length between animations |

## License

MIT
