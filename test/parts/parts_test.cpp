/* Rise N Shine: parts test.
 * Checks each piece of hardware on its own, one at a time.
 *
 * Flash:   pio run -e parts -t upload
 * Monitor: pio device monitor
 *
 * Type a number in the serial monitor to pick a test:
 *   1  I2C scan       finds the OLED (0x3C) and the AM2320 (0x5C)
 *   2  Climate        AM2320 temperature + humidity every 2 s
 *   3  Ultrasonic     distance 5 times a second
 *   4  Presence       prints WAVE and STANDING as they happen
 *   5  Light sensor   room brightness and dark / light, twice a second
 *   6  Controls       knob, B1 and touch pad (type 0 to leave: B1 is under test)
 *   7  OLED screen    text, a bar that follows the knob, bright / dim
 *   8  NeoPixel ring  each LED in turn, then red, green, blue, white
 *   9  Sound          DFPlayer track 1 and the backup buzzer
 *   0  stop the current test
 * Or press B1 to step to the next test.
 *
 * The on-board LED blinks once a second while the board is running.
 */

#include <Arduino.h>
#include <Wire.h>
#include <SSD1306Wire.h>
#include <Adafruit_NeoPixel.h>
#include <DFRobotDFPlayerMini.h>
#include "pins.h"
#include "climate.h"
#include "presence.h"
#include "room.h"
#include "controls.h"

const int RING_SIZE = 16;
const int TEST_COUNT = 9;

// 100 kHz: the OLED library defaults to 700 kHz, too fast for the AM2320 on the same wires
SSD1306Wire lcd(0x3c, SDA, SCL, GEOMETRY_128_64, I2C_ONE, 100000);
Adafruit_NeoPixel ring(RING_SIZE, NEOPIXEL, NEO_GRB + NEO_KHZ800);
HardwareSerial dfSerial(2);
DFRobotDFPlayerMini player;
Climate climate;
Presence presence;
Room room;
Controls controls;

int current = 0;            // which test is running, 0 = none
unsigned long lastRun = 0;  // millis() of the last reading
int step = 0;               // for tests that go through steps
bool lastButton = HIGH;

// ---------- 1. I2C scan ----------
void startI2CScan() {
  Serial.println("\n[1] I2C scan");
  bool oled = false, am = false;
  int found = 0;
  for (byte addr = 1; addr < 127; addr++) {
    // The AM2320 sleeps between readings; a first poke wakes it up.
    if (addr == 0x5C) { Wire.beginTransmission(addr); Wire.endTransmission(); delay(2); }
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  found device at 0x%02X\n", addr);
      found++;
      if (addr == 0x3C) oled = true;
      if (addr == 0x5C) am = true;
    }
  }
  if (found == 0) Serial.println("  nothing found: check SDA 21 / SCL 22 and power");
  Serial.printf("  OLED   0x3C: %s\n", oled ? "PASS" : "FAIL");
  Serial.printf("  AM2320 0x5C: %s\n", am ? "PASS" : "FAIL (it can miss a scan; run test 2 to be sure)");
  current = 0;  // one-shot test
}

// ---------- 2. Climate ----------
// Reads through the Climate class every 2 s. If that fails, the next turn
// reads the sensor by hand and prints each step, to show where it goes wrong.
bool rawNext = false;

void startClimate() {
  Serial.println("\n[2] Climate (AM2320)");
  if (climate.begin()) Serial.println("  PASS: the sensor answered");
  else Serial.println("  FAIL: no answer (check VDD / GND, SDA 21 / SCL 22)");
  Serial.println("  Breathe on the sensor: humidity should jump up.");
  lastRun = millis();   // the sensor was just read; wait the full 2 s
  rawNext = false;
}

// The AM2320's checksum (CRC-16/Modbus) over the first 6 bytes
uint16_t am2320Crc(const byte* data, int length) {
  uint16_t crc = 0xFFFF;
  for (int i = 0; i < length; i++) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++) crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
  }
  return crc;
}

void rawAM2320() {
  // 1. Wake it up. It is asleep, so it is expected NOT to answer this one.
  Wire.beginTransmission(0x5C);
  byte wake = Wire.endTransmission();
  delay(10);
  // 2. Ask for 4 bytes from register 0: humidity, then temperature
  Wire.beginTransmission(0x5C);
  Wire.write(0x03);
  Wire.write(0x00);
  Wire.write(4);
  byte ask = Wire.endTransmission();
  delay(2);
  // 3. Read the answer: 2 header bytes, 4 data bytes, 2 checksum bytes
  byte b[8] = {0};
  int got = Wire.requestFrom(0x5C, 8);
  for (int i = 0; i < got && i < 8; i++) b[i] = Wire.read();

  Serial.printf("  raw: wake=%d ask=%d (0 = ok, 2/3 = no answer, 5 = timeout)  got %d bytes:", wake, ask, got);
  for (int i = 0; i < 8; i++) Serial.printf(" %02X", b[i]);
  Serial.println();
  if (got != 8) { Serial.println("  raw: the sensor did not send its answer"); return; }

  uint16_t crc = am2320Crc(b, 6);
  bool crcOk = crc == (b[6] | (b[7] << 8));
  float h = ((b[2] << 8) | b[3]) / 10.0;
  float c = (((b[4] & 0x7F) << 8) | b[5]) / 10.0;
  if (b[4] & 0x80) c = -c;
  Serial.printf("  raw: %.1f C (%.1f F), %.1f %% humidity, checksum %s\n",
                c, c * 9 / 5 + 32, h, crcOk ? "OK" : "BAD");
}

void runClimate() {
  if (millis() - lastRun < 2000) return;  // the sensor needs 2 s between reads
  lastRun = millis();
  if (rawNext) {
    rawNext = false;
    rawAM2320();
    return;
  }
  if (!climate.read()) {
    Serial.println("  FAIL: no reading (raw read in 2 s to see why)");
    rawNext = true;
    return;
  }
  float f = climate.temperatureF();
  float h = climate.humidity();
  bool sane = f > 41 && f < 104 && h > 5 && h < 95;
  Serial.printf("  %.1f F  %.1f %% humidity   %s\n", f, h, sane ? "PASS" : "CHECK: numbers look off for a room");
}

// ---------- 3. Ultrasonic ----------
void startUltrasonic() {
  Serial.println("\n[3] Ultrasonic distance");
  Serial.println("  Move your hand from 5 cm out to 1 m: the number should follow it.");
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  digitalWrite(TRIG, LOW);
}

void runUltrasonic() {
  if (millis() - lastRun < 200) return;
  lastRun = millis();
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  unsigned long us = pulseIn(ECHO, HIGH, 30000);  // give up after 30 ms (~5 m)
  if (us == 0) {
    Serial.println("  no echo (nothing in range, or check TRIG 5 / ECHO 16)");
    return;
  }
  float cm = us / 58.0;  // sound goes out and back: 343 m/s -> 58 us per cm
  Serial.printf("  %6.1f cm\n", cm);
}

// ---------- 4. Presence ----------
bool wasStanding = false;
float learnedCm = -100;

void startPresence() {
  Serial.println("\n[4] Presence");
  Serial.println("  Keep still for 10 s while it learns the room");
  Serial.println("  Swipe a hand past the sensor -> WAVE");
  Serial.println("  Stand in front of it for 3 s -> STANDING");
  presence.begin();
  wasStanding = false;
  learnedCm = -100;
}

void runPresence() {
  presence.update();

  if (presence.knowsRoom() && fabs(presence.roomCm() - learnedCm) >= 5) {
    learnedCm = presence.roomCm();
    Serial.printf("  room      (usually %.0f cm)\n", learnedCm);
  }

  if (presence.handWaved()) {
    Serial.println("  WAVE");
  }

  bool standing = presence.isStandingInFront();
  if (standing && !wasStanding) Serial.println("  STANDING");
  if (!standing && wasStanding) Serial.println("  left");
  wasStanding = standing;
}

// ---------- 5. Light sensor ----------
bool wasDark = false;

void startLightSensor() {
  Serial.println("\n[5] Light sensor (LDR on pin 32)");
  Serial.println("  Cover it with your hand -> near 0 and DARK. Shine a phone light -> near 100.");
  Serial.println("  Note the numbers with the room lights on and off to tune room.cpp.");
  room.begin();
  wasDark = room.isDark();
}

void runLightSensor() {
  if (millis() - lastRun < 500) return;
  lastRun = millis();
  int percent = room.lightPercent();
  bool dark = room.isDark();
  Serial.printf("  %3d %%  %s%s\n", percent, dark ? "DARK" : "light",
                dark != wasDark ? "   <- changed" : "");
  if (percent == 0 || percent == 100) {
    Serial.println("  CHECK: stuck at the end? check 3.3V, the 10k to GND, and the wire to pin 32");
  }
  wasDark = dark;
}

// ---------- 6. Controls ----------
int shownKnob = -1;

void startControls() {
  Serial.println("\n[6] Controls");
  Serial.println("  Hands off the touch pad for a moment while it calibrates...");
  controls.begin();
  shownKnob = -1;
  Serial.println("  Turn the knob end to end (0 to 100). Press B1. Tap the pad.");
  Serial.println("  Each press or tap should print once. Type 0 to leave this test.");
}

void runControls() {
  controls.update();
  int knob = controls.knobPercent();
  if (knob != shownKnob) {
    Serial.printf("  knob %3d %%\n", knob);
    shownKnob = knob;
  }
  if (controls.buttonPressed()) Serial.println("  BUTTON");
  if (controls.padTapped()) Serial.println("  TAP");
}

// ---------- 7. OLED screen ----------
void startOLED() {
  Serial.println("\n[7] OLED screen");
  Serial.println("  You should see a border, \"OLED OK\", a seconds counter,");
  Serial.println("  and a bar that follows the knob. It switches bright / dim every 2 s.");
  Serial.println("  Blank? Run test 1: the screen should be at 0x3C.");
  step = 0;
}

void runOLED() {
  if (millis() - lastRun < 100) return;
  lastRun = millis();

  bool dim = (millis() / 2000) % 2 == 1;
  lcd.setContrast(dim ? 10 : 255);

  int knobWidth = map(analogRead(POT), 0, 4095, 0, 120);
  char seconds[16];
  snprintf(seconds, sizeof(seconds), "%lu s", millis() / 1000);

  lcd.clear();
  lcd.drawRect(0, 0, 128, 64);
  lcd.setFont(ArialMT_Plain_16);
  lcd.drawString(4, 2, "OLED OK");
  lcd.setFont(ArialMT_Plain_10);
  lcd.drawString(4, 22, seconds);
  lcd.drawString(80, 22, dim ? "dim" : "bright");
  lcd.drawRect(4, 44, 120, 14);
  lcd.fillRect(4, 44, knobWidth, 14);
  lcd.display();
}

void stopOLED() {
  lcd.setContrast(255);
  lcd.clear();
  lcd.display();
}

// ---------- 8. NeoPixel ring ----------
// Steps 0-15 light one LED at a time, then 16-19 fill the ring with one colour.
const int RING_STEPS = RING_SIZE + 4;

void startRing() {
  Serial.println("\n[8] NeoPixel ring");
  Serial.println("  Each LED lights in turn: all 16 should light, going round in order.");
  Serial.println("  Then the whole ring: red, green, blue, white.");
  Serial.println("  Red shows as green? The colour order is wrong (NEO_GRB vs NEO_RGB).");
  step = 0;
}

void runRing() {
  unsigned long gap = step < RING_SIZE ? 150 : 1000;
  if (millis() - lastRun < gap) return;
  lastRun = millis();

  ring.clear();
  if (step < RING_SIZE) {
    ring.setPixelColor(step, ring.Color(255, 160, 60));  // warm white
    if (step == 0) Serial.println("  going round...");
  } else {
    const char* names[] = {"red", "green", "blue", "white"};
    uint32_t colours[] = {ring.Color(255, 0, 0), ring.Color(0, 255, 0),
                          ring.Color(0, 0, 255), ring.Color(255, 255, 255)};
    int c = step - RING_SIZE;
    ring.fill(colours[c]);
    Serial.printf("  %s\n", names[c]);
  }
  ring.show();
  step = (step + 1) % RING_STEPS;
}

void stopRing() {
  ring.clear();
  ring.show();
}

// ---------- 9. Sound ----------
bool playerReady = false;
bool paused = false;
int volume = 15;  // 0 to 30

const int BUZZER_CHANNEL = 0;

void beep() {
  ledcWriteTone(BUZZER_CHANNEL, 880);  // A5
  delay(200);
  ledcWriteTone(BUZZER_CHANNEL, 0);
}

void startSound() {
  Serial.println("\n[9] Sound");
  Serial.println("  b = beep the backup buzzer (should work even without the DFPlayer)");
  dfSerial.begin(9600, SERIAL_8N1, DFPLAYER_RX, DFPLAYER_TX);
  bool answered = player.begin(dfSerial);
  if (!answered && player.readType() == TimeOut) {
    // Nothing came back at all, so the wiring is the problem.
    Serial.println("  DFPlayer FAIL: no answer.");
    Serial.println("  Check: TX/RX swapped? 1k resistor on RX? 5V and GND connected?");
    return;
  }
  Serial.println("  DFPlayer WIRING PASS: it answered.");

  // The card can take a couple of seconds to load after a reset, so ask a few times.
  int files = -1;
  for (int tries = 0; tries < 6 && files <= 0; tries++) {
    delay(500);
    files = player.readFileCounts();
  }
  if (files > 0) Serial.printf("  CARD PASS: %d file(s) on the SD card\n", files);
  else Serial.println("  CARD FAIL: can't read the SD card (FAT32? pushed in? files in /mp3?)");

  // Try to play anyway: if the LED on the DFPlayer lights up, the card works even if the count failed.
  playerReady = true;
  player.volume(volume);
  player.playMp3Folder(1);
  paused = false;
  Serial.println("  Playing mp3/0001.mp3.  + / - volume,  n next,  p pause/resume.  Did you hear it?");
}

void soundKey(char c) {
  if (c == 'b') { Serial.println("  beep"); beep(); return; }
  if (!playerReady) return;
  if (c == '+' && volume < 30) volume++;
  if (c == '-' && volume > 0) volume--;
  if (c == '+' || c == '-') { player.volume(volume); Serial.printf("  volume %d / 30\n", volume); }
  if (c == 'n') { player.next(); Serial.println("  next track"); }
  if (c == 'p') {
    if (paused) player.start(); else player.pause();
    paused = !paused;
    Serial.println(paused ? "  paused" : "  playing");
  }
}

void runSound() {
  if (playerReady && player.available() && player.readType() == DFPlayerError) {
    Serial.printf("  DFPlayer error code %d\n", player.read());
  }
}

void stopSound() {
  if (playerReady) player.stop();
  ledcWriteTone(BUZZER_CHANNEL, 0);
}

// ---------- menu ----------
void printMenu() {
  Serial.println("\n=== Rise N Shine parts test ===");
  Serial.println("  1  I2C scan");
  Serial.println("  2  Climate (AM2320)");
  Serial.println("  3  Ultrasonic distance");
  Serial.println("  4  Presence (wave / standing)");
  Serial.println("  5  Light sensor");
  Serial.println("  6  Controls (knob, B1, touch pad)");
  Serial.println("  7  OLED screen");
  Serial.println("  8  NeoPixel ring");
  Serial.println("  9  Sound (DFPlayer + buzzer)");
  Serial.println("  0  stop");
  Serial.println("Type a number, or press B1 for the next test.");
}

void stopCurrent() {
  if (current == 7) stopOLED();
  if (current == 8) stopRing();
  if (current == 9) stopSound();
}

void startTest(int n) {
  stopCurrent();
  current = n;
  lastRun = 0;
  switch (n) {
    case 1: startI2CScan(); break;
    case 2: startClimate(); break;
    case 3: startUltrasonic(); break;
    case 4: startPresence(); break;
    case 5: startLightSensor(); break;
    case 6: startControls(); break;
    case 7: startOLED(); break;
    case 8: startRing(); break;
    case 9: startSound(); break;
    default: current = 0; printMenu(); break;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  ledcSetup(BUZZER_CHANNEL, 5000, 8);   // this project's ESP32 core (2.0.x) uses channel numbers
  ledcAttachPin(BUZZER, BUZZER_CHANNEL);

  lcd.init();  // also starts I2C on SDA 21 / SCL 22
  lcd.flipScreenVertically();
  lcd.clear();
  lcd.display();

  ring.begin();
  ring.setBrightness(32);  // low, so the ring doesn't draw too much from USB
  ring.clear();
  ring.show();

  delay(500);
  printMenu();
}

void loop() {
  digitalWrite(LED, (millis() / 500) % 2);  // heartbeat

  while (Serial.available()) {
    char c = Serial.read();
    if (c >= '0' && c <= '9') startTest(c - '0');
    else if (current == 9) soundKey(c);
  }

  // B1 steps to the next test, except during test 6, which is testing B1 itself
  bool button = digitalRead(BUTTON);
  if (current != 6 && button == LOW && lastButton == HIGH) {
    delay(30);  // debounce
    startTest(current % TEST_COUNT + 1);
  }
  lastButton = button;

  if (current == 2) runClimate();
  if (current == 3) runUltrasonic();
  if (current == 4) runPresence();
  if (current == 5) runLightSensor();
  if (current == 6) runControls();
  if (current == 7) runOLED();
  if (current == 8) runRing();
  if (current == 9) runSound();
}