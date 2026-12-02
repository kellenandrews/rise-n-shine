// Presence: ultrasonic sensor. Tells a hand wave from a person standing there.
//   A hand passes in front and is gone again   -> handWaved()          (snooze)
//   Something blocks it for 3 seconds          -> stoodInFront()      (alarm off)
// Everything is judged against the room's usual distance, which it learns on its own.
#pragma once

class Presence {
public:
  void begin();
  void update();                       // call every loop; takes a reading about 16 times a second
  void setLearning(bool learning);     // learn the room only while this is true (the alarm is idle)

  float distanceCm();                  // latest distance, in centimeters
  bool knowsRoom();                    // false until the room has been steady for a while
  float roomCm();                      // the room's usual distance

  bool handWaved();                    // true once each time a hand passes
  bool stoodInFront();                 // true once each time someone arrives and stays 3 seconds
  bool isStandingInFront();            // true the whole time they stay

private:
  static const int RECENT_COUNT = 5;   // how many readings the median looks at
  float recentCm[RECENT_COUNT];
  int nextSlot = 0;
  float latestCm = 0;
  int readingsTaken = 0;               // nothing is judged until the recent readings are all real
  unsigned long lastReadingAt = 0;

  bool learning = true;
  bool roomKnown = false;
  float usualCm = 0;
  float steadyCm = 0;
  unsigned long steadySince = 0;

  bool handInFront = false;
  unsigned long handArrivedAt = 0;
  unsigned long lastWaveAt = 0;
  bool waveWaiting = false;            // a wave happened and nobody has asked yet

  bool personInFront = false;
  unsigned long personArrivedAt = 0;
  bool standing = false;
  bool standWaiting = false;           // someone stood there and nobody has asked yet

  float measureCm();
  float medianOfRecent();
  void learnRoom(unsigned long now);
  void checkForWave(unsigned long now);
  void checkForStanding(unsigned long now);
};
