# Outputs: light, sound, screen

How the clock's light, sleep sounds and screen work. The alarm sound itself is in `Sound` and `playTheRightSound()` in `RiseNShine.ino` (Kellen's).

## What each part does

| Part | Hardware | What it does | How you control it |
|---|---|---|---|
| Light | NeoPixel ring (16 LEDs) | Sunrise fade from deep red to orange to warm white while an alarm is in its sunrise window, ringing or snoozed. Dim amber night light the rest of the time: on at startup; after a sunrise it stays off for the day until tapped. | Touch pad: night light on/off |
| Sound | DFPlayer Mini + speaker | Sleep sounds loop all night and fade in and out. They stop when a sunrise starts, and the alarm plays its own track. | B1 button: Off → each sleep sound in turn → Off. Knob: volume. The web page can also pick one |
| Screen | OLED 128×64 | Big clock in the middle, next alarm and temperature/humidity on top, short messages on the bottom ("Snoozed until 7:39 AM", "Rain 30%", "Night light on"). Startup steps show on the splash screen. | Updates on its own |

## Files (all in `src/outputs/` unless noted)

- `light.h`, `light.cpp`: sunrise colors and the night light.
- `screen.h`, `screen.cpp`: draws the screen.
- `sleepsounds.h`, `sleepsounds.cpp`: the button/knob sleep-sound feature, with fades and an optional sleep timer.
- `sound.h`, `sound.cpp`: Kellen's DFPlayer and buzzer code, with `fadeTo()` and `volume()` added for gentle fades.
- `RiseNShine.ino` (in `src/`): creates everything and runs it every loop.

## Wiring

All pins come from `pins.h`, so nothing new had to be chosen.

**DFPlayer Mini**

| DFPlayer pin | Goes to |
|---|---|
| VCC | 5V (VIN on the ESP32 board) |
| GND | GND, shared with the ESP32 |
| RX | GPIO 26 (`DFPLAYER_TX`), through a 1 kΩ resistor |
| TX | GPIO 27 (`DFPLAYER_RX`) |
| SPK_1, SPK_2 | the two speaker wires (speaker 4–8 Ω, 3 W or less) |

- TX goes to RX and RX goes to TX. If the parts test says "no answer", swapping these two is the first thing to try.
- Do not connect either speaker wire to GND. The DFPlayer drives both sides.
- `pins.h` says "check against the MakerBoard header before wiring" for these pins. If you use different pins, change them there only.
- Loud volume on USB power can make the ESP32 reset. If that happens, keep the volume lower or add a 100–470 µF capacitor across the DFPlayer's VCC and GND.

**NeoPixel ring**: 5V, GND, and DIN to GPIO 25. A 330 Ω resistor in the data line and a large capacitor (about 1000 µF) across 5V/GND help. Full white on all 16 LEDs pulls about 1 A, so the brightness ceiling is set to 50% (`Light::DEFAULT_MAX_BRIGHTNESS`).

**OLED**: VCC to 3.3V, GND, SDA to GPIO 21, SCL to GPIO 22 (address 0x3C).

**Controls**: B1 is GPIO 0, the knob is GPIO 36, the touch pad is GPIO 4 (T0). All from the labs.

## SD card

Micro SD, 32 GB or less, FAT32, with a folder named `mp3`. The file numbers match the `Track` list in `sound.h`:

- Alarms: `0001.mp3` to `0005.mp3` (Morning Joy, Soft Plucks, Lo-fi, Dreamcore, Chime)
- Sleep sounds: `0011.mp3` to `0018.mp3` (white noise, brown noise, rain, ocean, pink noise, fan, thunderstorm, crickets)

With no card, alarms beep on the buzzer and sleep sounds don't play. On a Mac, run `dot_clean /Volumes/<card name>` before ejecting. Long tracks (30–60 min) work best for sleep sounds.

## Things to check

- **Touch pad sensitivity** and **knob** are read by Eric's `sensors/controls.cpp`.
- **Sleep sound defaults**: 30% until the knob is turned, all night (`SleepSounds::TIMER_MINUTES = 0`).
- **Brightness ceiling**: 50% (`Light::DEFAULT_MAX_BRIGHTNESS`) to stay safe on USB power.
- **Screen dimming**: `screen.setDim()` is ready for the light sensor (`Room`) but not called yet.

## Build

    pio run -e esp32dev -t upload
    pio device monitor

Uses the ESP32 Arduino core 3.x and later (`ledcAttach` by pin, not `ledcSetup`/`ledcAttachPin`).
