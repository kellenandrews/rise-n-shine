// Presence: ultrasonic sensor. Tells a hand wave from a person standing there.
//
// The numbers below come from recordings made on 11/30:
//   empty room        ~127 cm, plus stray readings around 96 cm
//   person standing   44-49 cm, steady, with the odd reading that misses them
//   hand wave          4-19 cm, often for only a single reading

#include <Arduino.h>
#include <algorithm>
#include "presence.h"
#include "pins.h"

// What counts as what
const float WAVE_MAX_CM = 25;                  // closer than this is a hand
const float STANDING_MAX_CM = 80;              // a person stands between 25 and 80 cm
const unsigned long STANDING_HOLD_MS = 3000;   // how long they must stay to count
const unsigned long WAVE_COOLDOWN_MS = 2000;   // one swipe counts as one wave

// The sensor itself
const unsigned long READING_GAP_MS = 60;       // about 16 readings a second
const unsigned long ECHO_TIMEOUT_US = 12000;   // stop listening after ~2 m
const float MICROSECONDS_PER_CM = 58.0;        // sound goes out and back
const float NOTHING_THERE_CM = 999;            // reported when no echo comes back


void Presence::begin() {
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  digitalWrite(TRIG, LOW);

  latestCm = NOTHING_THERE_CM;
  for (int i = 0; i < RECENT_COUNT; i++) {
    recentCm[i] = NOTHING_THERE_CM;
  }
}

void Presence::update() {
  unsigned long now = millis();
  if (now - lastReadingAt < READING_GAP_MS) return;
  lastReadingAt = now;

  latestCm = measureCm();
  recentCm[nextSlot] = latestCm;
  nextSlot = (nextSlot + 1) % RECENT_COUNT;

  checkForWave(now);
  checkForStanding(now);
}

float Presence::distanceCm() {
  return latestCm;
}

bool Presence::handWaved() {
  bool waved = waveWaiting;
  waveWaiting = false;   // report each wave only once
  return waved;
}

bool Presence::isStandingInFront() {
  return standing;
}


// A wave is quick, often one reading, so it is judged on the latest reading alone.
// That is safe because stray readings never come anywhere near this close.
void Presence::checkForWave(unsigned long now) {
  bool handIsClose = latestCm < WAVE_MAX_CM;
  bool cooledDown = now - lastWaveAt >= WAVE_COOLDOWN_MS;

  if (handIsClose && cooledDown) {
    waveWaiting = true;
    lastWaveAt = now;
  }
}

// Standing is judged on the median of the last few readings,
// so one reading that misses the person does not restart the timer.
void Presence::checkForStanding(unsigned long now) {
  float typicalCm = medianOfRecent();
  bool inRange = typicalCm >= WAVE_MAX_CM && typicalCm < STANDING_MAX_CM;

  if (!inRange) {
    personInRange = false;
    standing = false;
    return;
  }

  if (!personInRange) {   // they just arrived: start the timer
    personInRange = true;
    inRangeSince = now;
  }
  standing = now - inRangeSince >= STANDING_HOLD_MS;
}

// Send a short ping and time how long the echo takes to come back.
float Presence::measureCm() {
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  unsigned long echoMicroseconds = pulseIn(ECHO, HIGH, ECHO_TIMEOUT_US);
  if (echoMicroseconds == 0) return NOTHING_THERE_CM;
  return echoMicroseconds / MICROSECONDS_PER_CM;
}

// The middle value of the recent readings: ignores one odd reading either way.
float Presence::medianOfRecent() {
  float sorted[RECENT_COUNT];
  std::copy(recentCm, recentCm + RECENT_COUNT, sorted);
  std::sort(sorted, sorted + RECENT_COUNT);
  return sorted[RECENT_COUNT / 2];
}
