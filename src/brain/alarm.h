#pragma once

#include "sound.h"
#include "timekeeper.h"

enum class AlarmState {
  Idle,
  Sunrise,
  Ringing,
  Snoozed,
};

struct AlarmSettings {
  ClockTime time;
  bool enabled;
  int sunriseMinutes;
  int snoozeMinutes;
  Track sound;
  int volumePercent;
};

class Alarm {
public:
  void begin(AlarmSettings settings);
  void update(ClockTime now);

  AlarmState state();
  bool isRinging();
  float sunriseProgress();

  void snooze();
  void stop();
  void ringNow();     // skip straight to ringing (the site's test alarm)

  AlarmSettings settings();
  void setSettings(AlarmSettings settings);

private:
  AlarmSettings current = {};
  AlarmState currentState = AlarmState::Idle;
  ClockTime latestTime = {0, 0};
  ClockTime snoozedAt = {0, 0};
  bool doneForToday = false;
};
