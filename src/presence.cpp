// Presence: ultrasonic sensor. Tells a hand wave from a person standing there.
//
// It first learns the room: the distance that stays the same for 10 seconds
// (a wall, the bed, a lamp on the nightstand). Then it watches for changes:
//   hand wave   something much closer than usual that is gone again within 1 second
//   blocked     something closer than usual that stays for 3 seconds
// The room is only learned while the alarm is idle, so a person standing
// there during the alarm never becomes "the usual".

#include <Arduino.h>
#include <algorithm>
#include "presence.h"
#include "pins.h"

// Learning the room
const unsigned long LEARN_AFTER_MS = 10000;   // steady this long = the room
const float STEADY_FRACTION = 0.15;           // readings within 15% count as the same

// Hand wave
const float HAND_FRACTION = 0.5;              // closer than half the room's distance
const unsigned long WAVE_MAX_MS = 2000;       // and gone again within this long
const unsigned long WAVE_COOLDOWN_MS = 2000;  // one swipe counts as one wave

// Blocking (standing in front, or a hand held up)
const float PERSON_FRACTION = 0.75;           // closer than three quarters of the room's distance
const unsigned long STANDING_HOLD_MS = 3000;  // how long it must stay to count

// The sensor itself
const unsigned long READING_GAP_MS = 60;      // about 16 readings a second
const unsigned long ECHO_TIMEOUT_US = 12000;  // stop listening after ~2 m
const float MICROSECONDS_PER_CM = 58.0;       // sound goes out and back
const float FARTHEST_CM = ECHO_TIMEOUT_US / MICROSECONDS_PER_CM;   // reported when no echo comes back


void Presence::begin() {
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  digitalWrite(TRIG, LOW);

  latestCm = FARTHEST_CM;
  for (int i = 0; i < RECENT_COUNT; i++) {
    recentCm[i] = FARTHEST_CM;
  }
  readingsTaken = 0;
  roomKnown = false;
}

void Presence::update() {
  unsigned long now = millis();
  if (now - lastReadingAt < READING_GAP_MS) return;
  lastReadingAt = now;

  latestCm = measureCm();
  recentCm[nextSlot] = latestCm;
  nextSlot = (nextSlot + 1) % RECENT_COUNT;

  if (readingsTaken < RECENT_COUNT) {   // still filling up with real readings
    readingsTaken++;
    steadyCm = medianOfRecent();
    steadySince = now;
    return;
  }

  learnRoom(now);
  if (!roomKnown) return;
  checkForWave(now);
  checkForStanding(now);
}

void Presence::setLearning(bool learning) {
  this->learning = learning;
}

float Presence::distanceCm() {
  return latestCm;
}

bool Presence::knowsRoom() {
  return roomKnown;
}

float Presence::roomCm() {
  return usualCm;
}

bool Presence::handWaved() {
  bool waved = waveWaiting;
  waveWaiting = false;   // report each wave only once
  return waved;
}

bool Presence::stoodInFront() {
  bool stood = standWaiting;
  standWaiting = false;   // report each arrival only once
  return stood;
}

bool Presence::isStandingInFront() {
  return standing;
}


// Whatever stays at the same distance for 10 seconds is the room.
void Presence::learnRoom(unsigned long now) {
  float typicalCm = medianOfRecent();
  if (fabs(typicalCm - steadyCm) > steadyCm * STEADY_FRACTION) {   // something moved: start timing again
    steadyCm = typicalCm;
    steadySince = now;
    return;
  }
  if (learning && now - steadySince >= LEARN_AFTER_MS) {
    usualCm = steadyCm;
    roomKnown = true;
  }
}

// A wave comes and goes. Something that shows up and stays is not a wave,
// so the wave only counts once the reading is back to the usual distance.
void Presence::checkForWave(unsigned long now) {
  bool handClose = latestCm < usualCm * HAND_FRACTION;
  bool backToUsual = latestCm >= usualCm * PERSON_FRACTION;

  if (handClose && !handInFront) {
    handInFront = true;
    handArrivedAt = now;
  }
  if (backToUsual && handInFront) {
    handInFront = false;
    bool quick = now - handArrivedAt <= WAVE_MAX_MS;
    bool cooledDown = now - lastWaveAt >= WAVE_COOLDOWN_MS;
    if (quick && cooledDown) {
      waveWaiting = true;
      lastWaveAt = now;
    }
  }
}

// Standing is judged on the median of the last few readings,
// so one reading that misses the person does not restart the timer.
void Presence::checkForStanding(unsigned long now) {
  float typicalCm = medianOfRecent();
  bool inFront = typicalCm < usualCm * PERSON_FRACTION;

  if (!inFront) {
    personInFront = false;
    standing = false;
    return;
  }
  if (!personInFront) {   // they just arrived: start the timer
    personInFront = true;
    personArrivedAt = now;
  }
  bool wasStanding = standing;
  standing = now - personArrivedAt >= STANDING_HOLD_MS;
  if (standing && !wasStanding) standWaiting = true;
}

// Send a short ping and time how long the echo takes to come back.
float Presence::measureCm() {
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  unsigned long echoMicroseconds = pulseIn(ECHO, HIGH, ECHO_TIMEOUT_US);
  if (echoMicroseconds == 0) return FARTHEST_CM;
  return echoMicroseconds / MICROSECONDS_PER_CM;
}

// The middle value of the recent readings: ignores one odd reading either way.
float Presence::medianOfRecent() {
  float sorted[RECENT_COUNT];
  std::copy(recentCm, recentCm + RECENT_COUNT, sorted);
  std::sort(sorted, sorted + RECENT_COUNT);
  return sorted[RECENT_COUNT / 2];
}
