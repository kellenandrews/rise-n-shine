# Rise N Shine

**Project website:** https://giant-weta-224ylt.my.canva.site/risenshine

A sunrise alarm clock for CICS 256 (ESP32). The light brightens before the alarm, a wave snoozes it, and standing in front of it turns it off.

Team: Eric Bragg, Kellen Andrews, Kate Baranova

## Use

1. Turn on your phone hotspot. The clock joins it and prints the page address.
   No hotspot? Join the **Rise N Shine** WiFi and go to `192.168.4.1`.
2. Set alarms and sleep sounds on the page.
3. Wave to snooze. Block the sensor for 3 seconds to stop.

## Setup

- WiFi: copy `src/web/secrets.example.h` to `src/web/secrets.h` and add your hotspot name and password.
- Sounds: put the 13 MP3s in a folder named `mp3` on a FAT32 micro SD card. Alarms are `0001`–`0005`, sleep sounds `0011`–`0018` (see `src/outputs/sound.h`). No card means the alarm beeps on the buzzer.
- Pins: all in `src/pins.h`.

## Build

    pio run -t upload          # flash the clock
    pio device monitor         # see what it's doing
    pio run -e parts -t upload # test each sensor on its own
    pio test -e native         # laptop tests

## Code

Each part is its own class in `src/`, grouped into `brain/`, `memory/`, `web/`, `sensors/` and `outputs/`. `RiseNShine.ino` connects them.

- Done: Alarm, Alarms, TimeKeeper, Storage, SleepLog, Web, Presence, Sound
- To do: Light, Screen, Climate, Room, Controls

Outputs read `alarms.state()` and `alarms.sunriseProgress()` (0 to 1) in `loop()`.
