# Outputs: light, sound, screen

This is everything the clock shows and plays, except the alarm sound itself (that part is left for whoever builds the alarm, and the hook for it is ready).

## What each part does now

| Part | Hardware | What it does | How you control it |
|---|---|---|---|
| Light | NeoPixel ring (16 LEDs) | Sunrise fade from deep red to orange to warm white while an alarm is in its sunrise window, ringing or snoozed. Dim amber night light the rest of the time: on at startup, tap the touch pad to switch it off or on. After a sunrise it stays off for the day until tapped. | Touch pad: night light on/off |
| Sound | DFPlayer Mini + speaker | Loops white noise, rain or ocean all night, fading in and out gently. | B1 button: Off → White noise → Rain → Ocean → Off. Knob: volume |
| Screen | OLED 128×64 | Big clock in the middle, next alarm and temperature/humidity on top, short messages on the bottom ("Snoozed until 7:39 AM", "Rain 30%", "Night light on"). | Updates on its own |

## Files

New:
- `src/sound.cpp`: talks to the DFPlayer. Plays or loops a track, sets volume, fades volume smoothly.
- `src/sleepsounds.h`, `src/sleepsounds.cpp`: the white noise, rain and ocean feature (button, knob, fades, optional sleep timer).
- `src/light.cpp`: the sunrise colors and the night light.
- `src/screen.cpp`: draws the screen.
- `src/controls.cpp`: reads the button, knob and touch pad (the header was already there, with nothing behind it).

Changed:
- `src/sound.h`, `src/light.h`, `src/screen.h`, `src/controls.h`: same functions as before, with a few added (`update()`, `fadeTo()`, `showNoClock()`) and the private variables each class needs.
- `src/RiseNShine.ino`: creates the outputs, starts them in `setup()`, and runs them every `loop()`. The `ring` and `lcd` that used to be at the top now live inside `Light` and `Screen`. The clock also keeps running the light, sound and screen before the time is set (it used to stop at `if (!timeKeeper.isSet()) return;`).

Nothing in `alarm.cpp`, `alarms.cpp`, `web.cpp` or the tests changed.

## Wiring

All pins come from `pins.h`, so nothing new had to be chosen.

**DFPlayer Mini**

| DFPlayer pin | Goes to |
|---|---|
| VCC | 5V (VIN on the ESP32 board) |
| GND | GND, shared with the ESP32 |
| RX | GPIO 27 (`DFPLAYER_TX`), through a 1 kΩ resistor |
| TX | GPIO 26 (`DFPLAYER_RX`) |
| SPK_1, SPK_2 | the two speaker wires (speaker 4–8 Ω, 3 W or less) |

- TX goes to RX and RX goes to TX. If the parts test says "no answer", swapping these two is the first thing to try.
- Do not connect either speaker wire to GND. The DFPlayer drives both sides.
- `pins.h` says "check against the MakerBoard header before wiring" for 26 and 27. If you use different pins, change them there only.
- Loud volume on USB power can make the ESP32 reset. If that happens, keep the volume lower or add a 100–470 µF capacitor across the DFPlayer's VCC and GND.

**NeoPixel ring**: 5V, GND, and DIN to GPIO 25. A 330 Ω resistor in the data line and a large capacitor (about 1000 µF) across 5V/GND help. Full white on all 16 LEDs pulls about 1 A, so the brightness ceiling is set to 50% (`Light::DEFAULT_MAX_BRIGHTNESS`).

**OLED**: VCC to 3.3V, GND, SDA to GPIO 21, SCL to GPIO 22 (address 0x3C).

**Controls**: B1 is GPIO 0, the knob is GPIO 36, the touch pad is GPIO 4 (T0). All from the labs.

## SD card

1. Use a microSD card of 32 GB or less, formatted **FAT32**.
2. Make a folder named `mp3` at the top of the card.
3. Put the sounds in it, named with four digits:

```
SD card
└── mp3
    ├── 0001.mp3   alarm (for the alarm, later)
    ├── 0002.mp3   white noise
    ├── 0003.mp3   rain
    └── 0004.mp3   ocean
```

- The numbers match the `Track` list in `sound.h`, so the web page's sound menu and the files agree.
- Because the files are in the `mp3` folder, the order you copy them in doesn't matter.
- There is a short gap (about half a second) each time a track starts over. Long tracks (30–60 minutes) make the gap rare. Tracks under 2 seconds won't loop well.
- On a Mac, hidden `._` files can confuse the player. Run `dot_clean /Volumes/<card name>` before ejecting.
- Free sounds: freesound.org and pixabay.com/sound-effects have white noise, rain and ocean recordings. Check the license if the project will be shared.

Before trying the full clock, run the parts test (`pio run -e parts -t upload`, then type `3`). It already checks the DFPlayer and plays track 1.

## Things I guessed

- **Touch pad sensitivity**: `TOUCH_THRESHOLD = 40` in `controls.cpp`. This is the usual ESP32 value, but every pad is different. If taps are missed or happen by themselves, print `touchRead(T0)` with and without a finger and pick a number in between.
- **What the controls do**: the button cycling sleep sounds, the knob setting their volume, and the touch pad toggling the night light are my choices. They are easy to swap in `RiseNShine.ino`.
- **Sleep sound defaults**: start at 30% volume until the knob is turned, and play all night (`SleepSounds::TIMER_MINUTES = 0`). Set the timer to, say, 60 to fade out after an hour.
- **Temperature and humidity**: `climate.cpp` reads the AM2320 every 10 seconds for the screen, and saves one reading to the overnight log every 10 minutes (that's what the web page shows). If a teammate already wrote `climate.cpp`, keep theirs and drop mine.
- **Screen dimming**: `screen.setDim()` works, but nothing calls it yet because the light sensor (`Room`) isn't written.

## For the alarm sound

`Sound` is ready for it. In `RiseNShine.ino` there is a comment where it goes:

```cpp
// when the alarm starts ringing:
sound.setVolume(0);
sound.loop(alarms.activeSettings().sound);
sound.fadeTo(alarms.activeSettings().volumePercent, 30000);   // gentle 30 s ramp
// when it is snoozed or stopped:
sound.stop();
```

When the alarm starts its track, any sleep sound notices and switches itself off. While the alarm is ringing, the B1 button won't start a sleep sound over it.

## Checked

I couldn't build for the real ESP32 here because the cloud machine can't download the ESP32 tools. I checked every changed file compiles against stand-in versions of the libraries, and that the laptop-test files (`alarm.cpp`, `alarms.cpp`) still compile. Build with `pio run -e esp32dev` (plain `pio run` also tries the laptop-test setup, which isn't meant to build that way; use `pio test -e native` for those). The code uses the ESP32 Arduino core 3.x and later (`ledcAttach` by pin, not the old `ledcSetup`/`ledcAttachPin`).
