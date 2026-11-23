# Rise N Shine

CICS 256 final project (ESP32, PlatformIO). A sunrise alarm clock that wakes you with gradually brightening light and gentle sound, and only turns off once you get up and stand in front of it.

Team: Eric Bragg, Kellen Andrews, Kate Baranova

- `src/` — the project sketch. `pins.h` is the pin map from the labs.
- `labs/` — the lab projects, unchanged, for reference. Each one still builds on its own.
- `labs/processing/` — the Processing sketches from the serial labs.

## Build

Open the folder in VS Code with the PlatformIO extension, or:

    pio run -t upload
    pio device monitor
