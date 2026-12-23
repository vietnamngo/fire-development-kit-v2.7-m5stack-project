# Tilt Maze — M5Stack FIRE

Roll a ball through a randomly generated maze by physically tilting the board.
Reach the glowing green goal as fast as you can. A new maze is generated every
round, so no two runs are the same.

Built for the **M5Stack FIRE (v2.7, ESP32)** with [PlatformIO](https://platformio.org/).
Everything the game uses — screen, motion sensor, speaker, RGB side bars — is
already on the board, so there is nothing to wire up.

## Controls

| Button | Action |
|--------|--------|
| **A** (left)   | Re-center tilt — hold the board however is comfortable, then press A to make that "flat" |
| **B** (middle) | New maze / restart (also: next level after a win) |
| **C** (right)  | Pause / resume |

The RGB bars glow by ball speed and direction while you play, and flash green
when you solve a maze.

## Build & flash

Install PlatformIO (the VS Code extension, or `pip install platformio`), then
with the FIRE connected over USB:

```bash
pio run              # compile
pio run -t upload    # flash to the board
pio device monitor   # (optional) serial log at 115200
```

The first build downloads the ESP32 toolchain and the `M5Unified` / `FastLED`
libraries automatically.

## Tuning the tilt

Everything is at the top of `src/main.cpp`. If the controls feel off:

- **Ball moves opposite to your tilt** — flip `AX_SIGN` (left/right) or
  `AY_SIGN` (up/down) between `1.0f` and `-1.0f`.
- **Ball moves at 90° to your tilt** — set `SWAP_AXES` to `1`.
- **Too twitchy / too sluggish** — change `ACCEL_SCALE`.
- **Too slidey / too sticky** — change `FRICTION` (closer to 1.0 = more slide).
- **Bouncier walls** — raise `RESTITUTION` toward 1.0.

## LEDs

The FIRE's side bars are on GPIO 15. Most units chain both bars as a single
10-LED strip (`NUM_LEDS 10`). If only half of them light up, change `NUM_LEDS`
to `20`. If the LED library ever gets in the way, set `USE_LEDS 0` — the game
runs fine without it.

## Difficulty

The maze is a 9×7 cell grid (19×15 tiles). To make it bigger/harder, raise
`MW` and `MH` in `src/main.cpp`, keeping `MW*2+1 ≤ 20` and `MH*2+1 ≤ 15` for the
320×240 screen (so `MW ≤ 9`, `MH ≤ 7`). For a larger maze, also lower `TILE`.
