# Matchstick 0x02: Jacqui 2026

Holiday lights: four channels of 100 WS2812B LEDs driven by an M5Stack Stamp Pico. Four animations
(flames, runner, rain, twinkle) play in a loop, in colors that slowly drift around the color wheel.
Two buttons let you hold an animation or freeze the colors, and two LEDs on the board show what
the controller is doing. No HomeKit or WiFi.

---

# User manual

## At a glance

| Control | What it does |
|---------|--------------|
| **SW1** (button S1 on the board, GPIO0) | **Animation lock.** Press to hold the current animation. Press again to unlock and move on to the next animation. |
| **Hue button** (button S2 on the board, GPIO39) | **Hue lock.** Press to freeze the colors. Press again to let them drift again. |

| LED | Meaning |
|-----------|---------|
| **D1** off | Animation unlocked: the animations change by themselves |
| **D1** flashing (4 times a second) | Animation lock **pending**: waiting for a crossfade to finish, then it will lock. Button presses are ignored until it stops flashing |
| **D1** solid on | Animation **locked** |
| **RGB LED** (onboard) breathing, slowly dimming and brightening | Hue **unlocked**: the colors are drifting |
| **RGB LED** solid | Hue **locked**: the colors are frozen |
| **RGB LED** color | The current color of channel 1 (the other channels are close to it) |

Each button press toggles its lock. Buttons ignore contact bounce, act as soon as the press is
confirmed, and don't repeat if you hold them down.

## The animations

All four channels run the same animation at the same time, each in its own slightly different
color. The animation loops in this order, forever:

1. **Flames**: candle-light shimmer, with flames that heat up (the hottest part turns whiter), burn
   through the fuel under them, then fizzle out to dark. The fuel grows back after a short cool
   off. Flames spark neighbors a little way down the strand, so they spread. The more a flame
   heats up, the more erratic its flicker gets.
2. **Runner**: soft blobs of light travel along the strand.
3. **Rain**: soft raindrops fade in and out over a gently shimmering base.
4. **Twinkle**: bright sparkles pop on single LEDs in the three colors, then fade away, over a gently shimmering base.

**Timing.** Each animation runs for about 3 minutes. Then the next one fades in over 30 seconds,
while the old one fades out. A full loop takes about 12 minutes.

**Colors.** Three colors are in play at once, spaced evenly around the wheel, and they all drift
around the wheel together, one full turn per minute. When the lights start, channel 1 picks a random
color and channels 2 to 4 start within about 30 degrees of it, so the strands match each other
without being identical.

## Holding an animation (animation lock)

Press **SW1** to hold the animation you like. D1 lights up solid.

- While locked, the animation never changes by itself, however long you leave it.
- Press **SW1** again to unlock. The lights **immediately start a 30-second crossfade to the next
  animation**, D1 goes off, and automatic changes resume.
- That means pressing SW1 twice (lock, then unlock) is the way to **skip to the next animation**.

**If you press SW1 during a crossfade**, the lock can't engage until the crossfade ends. D1 flashes
to tell you so, and the lights lock on the animation that was fading *in*. While D1 flashes (up to
30 seconds), further presses of SW1 are ignored. When D1 stops flashing and stays on, it is locked.
You can always unlock a locked animation straight away, because a lock never overlaps a crossfade.

Because each skip is a full 30-second crossfade, and presses are ignored during a pending lock, you
can't skip through animations faster than one per crossfade.

## Freezing the colors (hue lock)

Press the **hue button** to stop the colors drifting around the wheel. The RGB LED stops breathing
and stays solid, in the frozen color.

- The animations keep changing as usual. Only the colors are frozen.
- Press the hue button again to let the colors drift again. They continue from where they froze,
  with no jump.
- The hue lock works at any time, including during a crossfade, and is independent of the animation
  lock. You can use either, both, or neither.

## Common tasks

| I want to... | Do this |
|--------------|---------|
| Keep the animation I'm looking at | Press SW1. Wait for D1 to be solid (if it flashes, wait for it to stop) |
| Go back to automatic cycling | Press SW1 once more (this also moves to the next animation) |
| Skip to the next animation | Press SW1 twice. If the first press makes D1 flash, wait until it is solid, then press again |
| Keep this color scheme | Press the hue button. The RGB LED stops breathing |
| Let the colors move again | Press the hue button again |
| Hold one animation *and* one color scheme | Press both buttons |
| Tell if anything is locked | D1 on = animation locked. RGB LED solid = hue locked |

## When the power goes off

Both locks are remembered. After a power cycle, a locked animation comes back locked on the same
animation (D1 on), and a locked hue comes back with the same colors on every channel (RGB LED
solid). A setting that was unlocked comes back unlocked: the animations start at flames, and the
colors start fresh from a random color.

- A lock that was still **pending** (D1 flashing) when the power went off was not saved yet, so the
  lights come back unlocked.
- If the saved settings are missing or damaged in any way, the lights ignore them, start unlocked
  and cycle normally, and replace the saved settings with clean ones. The saved data is checked
  before it is used (size, signature, version, checksum and value ranges).

## Troubleshooting

| What you see | Likely reason |
|--------------|---------------|
| SW1 does nothing | D1 is flashing: a lock is pending, and presses are ignored until it finishes. Wait for the crossfade to end (up to 30 s) |
| I pressed SW1 twice but the animation didn't change | The first press landed during a crossfade, so it became a pending lock (D1 flashing) and the second press was ignored. Wait for D1 to be solid, then press again |
| The RGB LED never breathes | The hue is locked. Press the hue button |
| The hue button does nothing | GPIO39 is input-only and has no internal pull-up, so the button relies on a pull-up resistor on the board. If the board lacks one, the button can't be read |
| The lights came back unlocked after I unplugged them | The lock hadn't taken effect (D1 was still flashing), or the saved settings were damaged and were reset |
| Colors look wrong (red looks green, etc.) | The LED color order is wrong. Run the color check below |

---

# Building and hardware

## Hardware

- **Controller:** M5Stack Stamp Pico (ESP32-PICO-D4). PlatformIO board `pico32`, Arduino framework.
- **LEDs:** 4 strands of 100 WS2812B pixels (5 V, one data line each), color order GRB.
- **Brightness:** the strands are capped at 191/255, about 75% (`STRAND_BRIGHTNESS`), to limit power draw.
  The RGB LED is much dimmer: it breathes between values 25 and 75 (`MIN_VALUE` and `MAX_VALUE` in
  `src/holiday/controls/breath.h`), and the same cap applies on top.

| Function | GPIO | Notes |
|----------|------|-------|
| Channel 1 data | 26 | WS2812B strand 1 |
| Channel 2 data | 18 | WS2812B strand 2 |
| Channel 3 data | 19 | WS2812B strand 3 |
| Channel 4 data | 25 | WS2812B strand 4 |
| SW1 (animation lock button, S1) | 0 | active low, internal pull-up |
| Hue lock button (S2) | 39 | active low, input only, no internal pull-up (relies on the board's pull-up) |
| D1 | 22 | single-color LED (on/off only), driven high to light |
| RGB LED | 27 | onboard SK6812 RGB pixel (GRB) |
| USB serial | - | 115200 baud, log output and the color test's advance key |

Pins are defined in `src/config.h`.

- GPIO0 is a boot-strapping pin: don't hold SW1 while the board powers up or resets, or it
  enters the bootloader. Hold it on purpose to flash a board that won't connect.
- Power: 100 pixels draw up to about 6 A each at full white, so 4 strands can draw up to about 24 A.
  At the 75% brightness cap, all-white would still draw about 18 A (4.5 A per strand). The animations
  stay well below that, since most pixels are dim or colored, but size the 5 V supply for the worst
  case and share ground between the supply and the controller.

## Step 1: check the color order

    make flash-colortest

The first 100 LEDs of every channel light up RED, sent as `COLOR_ORDER` (default `GRB`). If they
look red, the order is right. Press SW1 (GPIO0) or any serial key for GREEN, then BLUE. If a color is
wrong, fix `COLOR_ORDER` in `platformio.ini` (table in `src/colortest/main.cpp`).

## Step 2: flash the lights

    make flash-holiday

To work on one animation, `make flash-flames` boots straight into flames and stays there
(`START_ANIM` and `HOLD_ANIM`, below). The loop order, names and lap counts are in
`src/holiday/animations/registry.h`.

## Settings (`platformio.ini`)

| Flag | Default | Meaning |
|------|---------|---------|
| `COLOR_ORDER` | `GRB` | LED color order from step 1 |
| `STRAND_LEDS` | `100` | LEDs per channel |
| `STRAND_BRIGHTNESS` | `191` | global FastLED brightness (0-255); 191 is about 75% |
| `HUE_CYCLE_MS` | `60000` | time for the colors to go once around the wheel |
| `TWINKLE_LAPS` / `RAIN_LAPS` / `RUNNER_LAPS` / `FLAMES_LAPS` | `3` each | color-wheel laps before moving to the next animation |
| `FADE_MS` | `30000` | crossfade length between animations |
| `START_ANIM` | `3` (flames) | animation to start on, by id: 0 twinkle, 1 rain, 2 runner, 3 flames |
| `HOLD_ANIM` | `0` | `1` = never switch automatically (SW1 still locks and unlocks) |

Flames tunables are at the top of `src/holiday/animations/triadic_flames.h`.

## How it works

Everything is under `src/holiday/`:

| File | What it does |
|------|--------------|
| `main.cpp` | Setup and the main loop: buttons, the two indicator LEDs, saving locks, 20 fps frame tick |
| `channel.h` | One strand: its animations, hue clock, crossfade and lock state machine |
| `hue_clock.h` | The drifting hue, one lap per `HUE_CYCLE_MS`, with the hue lock |
| `crossfade.h` | Timing and blend weight of the `FADE_MS` crossfade |
| `constants.h` | Strand length and frame time shared by everything |
| `animations/animation.h` | The interface every animation implements (`reset`, `update`, `render`) |
| `animations/registry.h` | The animation list: ids, names, lap counts, loop order |
| `animations/triadic_*.h` | The four animations: twinkle, rain, runner and flames |
| `animations/common.h` | Triadic color picking and the shimmering base layer the animations share |
| `controls/anim_fsm.h` | The animation lock / crossfade state machine and the D1 pattern |
| `controls/button_fsm.h` | Button debouncing (30 ms), as a small state machine |
| `controls/lock_state.h` | The saved 16-byte record (magic, version, lock flags, held animation, frozen hues, CRC-32) and its validation |
| `controls/lock_store.h` | Reads and writes that record in the ESP32's flash (NVS), only when a lock changes |
| `controls/breath.h` | The RGB LED's breathing curve (4 s period, brightness 25 to 75) |

The state machine's transition table is checked at compile time, and a lock never coexists with a
running crossfade.

### Adding an animation

1. Write a class in `src/holiday/animations/` that extends `Animation` (`reset`, `update`, `render`).
2. In `animations/registry.h`: include it, add its id at the end of `AnimId` (ids are saved in flash
   with a lock, so never renumber), a row in `ANIM_INFO` (name and lap count), a place in
   `ANIM_ORDER`, and an instance plus a case in `AnimationSet`. The build fails if `ANIM_ORDER`
   doesn't list every animation exactly once.

## License

MIT
