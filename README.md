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

## Parts

From the MakerBag / lab: ESP32 MakerBoard, capacitive touch (copper tape pad), NeoPixel ring, OLED, ultrasonic sensor, LDR (photoresistor), potentiometer.

Ordered: AM2320 I2C temperature and humidity sensor, DFPlayer Mini + audio amp + speaker.

## Plan

### Hardware

- [x] Order and purchase items
- [ ] 3D print case
- [ ] Put the parts together on a breadboard
- [ ] Condense the circuit to fit in the 3D case

### Software

- [ ] Show the time and next alarm on the OLED
- [ ] NeoPixel brightens before the alarm
- [ ] Dim NeoPixel light when dark in the room
- [ ] DFPlayer plays the alarm and sleep sounds
- [ ] Show temperature and humidity on the OLED
- [ ] Ultrasonic detects a hand and snoozes
- [ ] Alarm only stops when you stand in front of the clock
- [ ] Potentiometer controls brightness
- [ ] Save temperature and humidity readings overnight
- [ ] Set alarms and sound volumes on the web page
- [ ] Show the overnight log on the web page

### Who does what

- Kate: web page and case
- Kellen: hardware and sensors
- Eric: light, sound, and display
