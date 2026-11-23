// Alarm: the rules of the clock. No sensors or lights in here, only decisions.
#pragma once

#include "sound.h"
#include "timekeeper.h"

enum class AlarmState {
  Idle,      // nothing happening
  Sunrise,   // light is brightening, alarm has not sounded yet
  Ringing,   // alarm sound is playing
  Snoozed,   // quiet for a few minutes, will ring again
};

struct AlarmSettings {
  ClockTime time;       // when the alarm rings
  bool enabled;
  int sunriseMinutes;   // how long before `time` the light starts
  int snoozeMinutes;
  Track sound;
  int volumePercent;
};

class Alarm {
public:
  void begin(AlarmSettings settings);
  void update(ClockTime now);    // call every loop; moves between states

  AlarmState state();
  bool isRinging();
  float sunriseProgress();       // 0.0 to 1.0 during Sunrise, 1.0 while Ringing, else 0.0

  void snooze();                 // Ringing -> Snoozed
  void stop();                   // Ringing or Snoozed -> Idle, until tomorrow

  AlarmSettings settings();
  void setSettings(AlarmSettings settings);
};
