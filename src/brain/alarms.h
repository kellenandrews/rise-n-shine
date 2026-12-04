// Alarms: the list of alarms, like the iPhone's Alarms screen.
// Each alarm follows its own rules (see Alarm). This class answers for the whole list:
// the clock follows whichever alarm is furthest along (Ringing, then Snoozed, then Sunrise).
#pragma once

#include "alarm.h"

class Alarms {
public:
  static const int MAX_ALARMS = 10;
  static const int TEST_ALARM = MAX_ALARMS;   // activeIndex() while the test alarm is the one going

  void begin(const AlarmSettings* list, int count);
  void update(ClockTime now);

  int count();
  AlarmSettings settings(int index);
  int add(AlarmSettings settings);                 // the new alarm's index, or -1 when the list is full
  void change(int index, AlarmSettings settings);
  void remove(int index);

  AlarmState state();                // the state of the alarm furthest along
  bool isRinging();
  float sunriseProgress();           // the brightest sunrise of all the alarms
  int activeIndex();                 // which alarm that is, or -1 when they are all idle
  AlarmSettings activeSettings();    // its sound, volume, snooze length

  void snooze();                     // snoozes every ringing alarm
  void stop();                       // stops every alarm that is going

  // Rings a test alarm right now, to try the sound, snooze and stop. It isn't in the list,
  // isn't saved, and a snooze just ends it.
  void ringTest(Track sound, int volumePercent);

private:
  Alarm alarms[MAX_ALARMS];
  int stored = 0;
  Alarm testAlarm;

  bool isValid(int index);
};
