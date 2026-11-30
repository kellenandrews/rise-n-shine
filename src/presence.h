// Presence: ultrasonic sensor. Tells a hand wave from a person standing there.
//   Wave a hand close to the sensor   -> handWaved()          (snooze)
//   Stand in front of it for 3 seconds -> isStandingInFront() (alarm off)
#pragma once

class Presence {
public:
  void begin();
  void update();              // call every loop; takes a reading about 16 times a second
  float distanceCm();         // latest distance, in centimeters
  bool handWaved();           // true once each time a hand passes close
  bool isStandingInFront();   // true while someone has stayed in range for 3 seconds

private:
  static const int RECENT_COUNT = 5;   // how many readings the median looks at
  float recentCm[RECENT_COUNT];
  int nextSlot = 0;
  float latestCm = 0;

  unsigned long lastReadingAt = 0;
  unsigned long lastWaveAt = 0;
  bool waveWaiting = false;            // a wave happened and nobody has asked yet

  bool personInRange = false;
  unsigned long inRangeSince = 0;
  bool standing = false;

  float measureCm();
  float medianOfRecent();
  void checkForWave(unsigned long now);
  void checkForStanding(unsigned long now);
};
