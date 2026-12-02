# Rise N Shine

CICS 256 final project (ESP32, PlatformIO). A sunrise alarm clock: the light brightens before the alarm, a hand wave snoozes it, and it only turns off once you get up and stand in front of it.

Team: Eric Bragg, Kellen Andrews, Kate Baranova. Demo: Friday 12/4.

## Using it

- **Phone page.** Turn on your phone's hotspot (Settings > Personal Hotspot, keep that screen open). The clock joins it and prints the page address on the serial monitor. If it can't join, it starts its own WiFi called **Rise N Shine**: join it and open `http://192.168.4.1`. The page sets the clock from your phone automatically.
- **Alarms.** Up to 10, like the iPhone Clock app: tap **+** to add, tap one to edit or delete, flip the switch to turn it on or off. Each alarm has its own time, sunrise length, snooze length, sound and volume. Alarms survive being unplugged.
- **Waking up.** The sunrise starts before the alarm time. When it rings: **wave** a hand past the sensor to snooze, or **block the sensor for 3 seconds** (stand in front of it) to stop. Snooze and Stop are also on the phone page.
- **Sleep sounds.** Pick one on the phone page and press Play. It repeats all night and stops by itself when a sunrise starts.

The sensor learns the room on its own: keep out of its way for about 10 seconds after the clock starts.

## SD card

The DFPlayer plays MP3s from an `mp3` folder on a FAT32 micro SD card. Without a card, alarms beep on the board's buzzer instead and sleep sounds are off.

| File | Alarm sound | | File | Sleep sound |
|---|---|---|---|---|
| `mp3/0001.mp3` | Morning Joy | | `mp3/0011.mp3` | White noise |
| `mp3/0002.mp3` | Soft Plucks | | `mp3/0012.mp3` | Brown noise |
| `mp3/0003.mp3` | Lo-fi | | `mp3/0013.mp3` | Rain |
| `mp3/0004.mp3` | Dreamcore | | `mp3/0014.mp3` | Ocean |
| `mp3/0005.mp3` | Chime | | `mp3/0015.mp3` | Pink noise |
| | | | `mp3/0016.mp3` | Fan |
| | | | `mp3/0017.mp3` | Thunderstorm |
| | | | `mp3/0018.mp3` | Crickets |

The sounds are from Pixabay (free, no credit needed). The track numbers live in `src/sound.h`.

## Wiring

All pins are in `src/pins.h` and nowhere else.

| Part | Pins |
|---|---|
| OLED | I2C: SDA 21, SCL 22 (address 0x3C) |
| AM2320 temperature / humidity | I2C: SDA 21, SCL 22 (address 0x5C), 3V3 |
| Ultrasonic | TRIG 5, ECHO 16 |
| DFPlayer Mini | RX 26 (through a 1 kΩ resistor to the DFPlayer's RX), TX 27, 5V |
| Buzzer (backup sound) | 17 |
| NeoPixel ring | 25 |
| Photoresistor (LDR) | 32 |
| Knob | 36 |
| Button B1 | 0 |
| Touch pad | T0 (GPIO 4) |

## WiFi

Copy `src/secrets.example.h` to `src/secrets.h` and put your hotspot's name and password in it. `secrets.h` is ignored by git, so it never gets committed. The ESP32 only sees 2.4 GHz networks (on an iPhone, turn on **Maximize Compatibility**). If joining fails, the serial monitor lists every network the clock can see, so you can copy the exact name.

## Build and test

Open the folder in VS Code with the PlatformIO extension (the Upload button flashes the clock), or:

    pio run -t upload                  # flash the clock
    pio device monitor                 # watch what it's doing

    pio run -e parts -t upload         # flash the parts test: check each sensor on its own
    pio test -e native                 # laptop tests, no board needed

If `pio` isn't found, use `~/.platformio/penv/bin/pio`. Close the serial monitor before uploading, or the port is busy.

The serial monitor describes everything that happens, for example:

    Alarm added: 7:30 AM, on, 30 min sunrise, 9 min snooze, Morning Joy sound at 60%
    7:00 AM  Sunrise started, the alarm rings at 7:30 AM
    7:30 AM  Alarm ringing
    Hand wave seen
    7:30 AM  Snoozed until 7:39 AM

## How the code fits together

One class per part, each in its own file in `src/`. `RiseNShine.ino` is where they meet: every loop it reads the inputs, asks the alarms what should happen, and tells the outputs.

| Class | What it does | Status |
|---|---|---|
| `Alarm` | The rules for one alarm, with no hardware: Idle → Sunrise → Ringing → Snoozed, and how far along the sunrise is (0 to 1) | Done, laptop tests |
| `Alarms` | The list of alarms. The clock follows whichever is furthest along | Done, laptop tests |
| `TimeKeeper` | The time, from the internet or the phone, in Eastern time | Done |
| `Storage` | Saves the alarms in flash so they survive a power loss | Done |
| `SleepLog` | The last 12 hours of temperature and humidity | Done, laptop tests; waits on Climate |
| `Web` | WiFi and the phone page | Done |
| `Presence` | Ultrasonic: learns the room, then spots waves and blocks | Done |
| `Sound` | DFPlayer and speaker, with the buzzer as a backup | Done; needs the SD card to test MP3s |
| `Light` | NeoPixel sunrise and night light | To do |
| `Screen` | OLED: time, next alarm, temperature | To do |
| `Climate` | AM2320 temperature and humidity | To do |
| `Room` | How bright the room is | To do |
| `Controls` | Knob, button, touch pad | To do |

To hook in an output, use these in `loop()`:

- `alarms.state()`: Idle, Sunrise, Ringing or Snoozed
- `alarms.sunriseProgress()`: 0 to 1, for the light's brightness
- `alarms.activeSettings()`: the going alarm's sound and volume
- `timeKeeper.now()`: the time of day

Once `Climate` works, add `sleepLog.record({now, climate.temperatureF(), climate.humidity()})` every 10 minutes and the readings show up on the phone page.

## Folders

- `src/`: the clock
- `test/`: laptop tests (`test_*`) and the parts test (`parts/`)
- `labs/`: the lab projects, unchanged, for reference
