/* Rise N Shine: parts test.
 * Checks each piece of hardware on its own, one at a time.
 *
 * Flash:   pio run -e parts -t upload
 * Monitor: pio device monitor
 *
 * Type a number in the serial monitor to pick a test:
 *   1  I2C scan       (finds the OLED 0x3C and the AM2320 0x5C)
 *   2  AM2320         (temperature + humidity every 2 s)
 *   3  DFPlayer       (plays track 1;  + / - volume,  n next track,  p pause/resume)
 *   4  Ultrasonic     (distance 5 times a second)
 *   5  Presence       (prints WAVE and STANDING as they happen)
 *   6  Potentiometer  (knob position, 0 to 100 %)
 *   0  stop the current test
 * Or press B1 to step to the next test.
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_AM2320.h>
#include <DFRobotDFPlayerMini.h>
#include "pins.h"
#include "presence.h"

Adafruit_AM2320 am2320;
HardwareSerial dfSerial(2);
DFRobotDFPlayerMini player;
Presence presence;

int current = 0;            // which test is running, 0 = none
unsigned long lastRun = 0;  // millis() of the last reading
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

// ---------- 2. AM2320 ----------
void startAM2320() {
  Serial.println("\n[2] AM2320 temperature / humidity");
  Serial.println("  Breathe on the sensor: humidity should jump up.");
  am2320.begin();
}

void runAM2320() {
  if (millis() - lastRun < 2000) return;  // the sensor needs 2 s between reads
  lastRun = millis();
  float t = am2320.readTemperature();
  float h = am2320.readHumidity();
  if (isnan(t) || isnan(h)) {
    Serial.println("  FAIL: no reading (check wiring, and the pull-ups on SDA/SCL)");
    return;
  }
  bool sane = t > 5 && t < 40 && h > 5 && h < 95;
  Serial.printf("  %.1f C  %.1f F  %.1f %% humidity   %s\n",
                t, t * 9 / 5 + 32, h, sane ? "PASS" : "CHECK: numbers look off for a room");
}

// ---------- 3. DFPlayer ----------
bool playerReady = false;
bool paused = false;
int volume = 15;  // 0 to 30

void startDFPlayer() {
  Serial.println("\n[3] DFPlayer");
  dfSerial.begin(9600, SERIAL_8N1, DFPLAYER_RX, DFPLAYER_TX);
  bool answered = player.begin(dfSerial);
  if (!answered && player.readType() == TimeOut) {
    // Nothing came back at all, so the wiring is the problem.
    Serial.println("  FAIL: no answer from the DFPlayer.");
    Serial.println("  Check: TX/RX swapped? 1k resistor on RX? 5V and GND connected?");
    current = 0;
    return;
  }
  Serial.println("  WIRING PASS: the DFPlayer answered.");

  // The card can take a couple of seconds to load after a reset, so ask a few times.
  int files = -1;
  for (int tries = 0; tries < 6 && files <= 0; tries++) {
    delay(500);
    files = player.readFileCounts();
  }
  if (files > 0) {
    Serial.printf("  CARD PASS: %d file(s) on the SD card\n", files);
  } else {
    Serial.println("  CARD FAIL: can't read the SD card.");
    Serial.println("  Check: card pushed in until it clicks? Formatted FAT32 (MS-DOS FAT)? VCC on 5V, not 3.3V?");
  }

  // Try to play anyway: if the blue LED lights up, the card works even if the count failed.
  playerReady = true;
  player.volume(volume);
  player.play(1);
  paused = false;
  Serial.println("  Playing the first file on the card.  + / - volume,  n next,  p pause/resume.");
  Serial.println("  Did you hear it? Is the LED on the DFPlayer lit?");
}

void dfPlayerKey(char c) {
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

void runDFPlayer() {
  if (playerReady && player.available() && player.readType() == DFPlayerError) {
    Serial.printf("  DFPlayer error code %d\n", player.read());
  }
}

void stopDFPlayer() {
  if (playerReady) player.stop();
}

// ---------- 4. Ultrasonic ----------
void startUltrasonic() {
  Serial.println("\n[4] Ultrasonic distance");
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

// ---------- 5. Presence ----------
bool wasStanding = false;
float learnedCm = -100;

void startPresence() {
  Serial.println("\n[5] Presence");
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

// ---------- 6. Potentiometer ----------
void startPot() {
  Serial.println("\n[6] Potentiometer");
  Serial.println("  Turn the knob all the way both ways: it should go from about 0 % to 100 %.");
}

void runPot() {
  if (millis() - lastRun < 200) return;
  lastRun = millis();
  int raw = analogRead(POT);  // 0 to 4095
  int percent = raw * 100 / 4095;
  Serial.printf("  %4d   %3d %%\n", raw, percent);
}

// ---------- menu ----------
void printMenu() {
  Serial.println("\n=== Rise N Shine parts test ===");
  Serial.println("  1  I2C scan");
  Serial.println("  2  AM2320 temperature / humidity");
  Serial.println("  3  DFPlayer sound");
  Serial.println("  4  Ultrasonic distance");
  Serial.println("  5  Presence (wave / standing)");
  Serial.println("  6  Potentiometer");
  Serial.println("  0  stop");
  Serial.println("Type a number, or press B1 for the next test.");
}

void startTest(int n) {
  if (current == 3) stopDFPlayer();
  current = n;
  lastRun = 0;
  switch (n) {
    case 1: startI2CScan(); break;
    case 2: startAM2320(); break;
    case 3: startDFPlayer(); break;
    case 4: startUltrasonic(); break;
    case 5: startPresence(); break;
    case 6: startPot(); break;
    default: current = 0; printMenu(); break;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON, INPUT_PULLUP);
  Wire.begin();  // SDA 21, SCL 22
  delay(500);
  printMenu();
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c >= '0' && c <= '6') startTest(c - '0');
    else if (current == 3) dfPlayerKey(c);
  }

  bool button = digitalRead(BUTTON);
  if (button == LOW && lastButton == HIGH) {
    delay(30);  // debounce
    startTest(current % 6 + 1);
  }
  lastButton = button;

  if (current == 2) runAM2320();
  if (current == 3) runDFPlayer();
  if (current == 4) runUltrasonic();
  if (current == 5) runPresence();
  if (current == 6) runPot();
}
