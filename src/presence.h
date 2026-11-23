// Presence: ultrasonic sensor. Tells a hand wave from a person standing there.
#pragma once

class Presence {
public:
  void begin();
  void update();              // call every loop; takes one distance reading
  float distanceCm();         // latest distance, in centimeters
  bool handWaved();           // true once when something passes close and leaves quickly
  bool isStandingInFront();   // true while someone has stayed in range for a few seconds
};
