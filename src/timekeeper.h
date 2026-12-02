// TimeKeeper: knows what time it is (synced over WiFi, or set from a phone).
#pragma once

// A time of day, 24-hour. 7:30 AM is {7, 30}.
struct ClockTime {
  int hour;
  int minute;
};

int minutesBetween(ClockTime from, ClockTime to);   // going forward, wraps past midnight: 0 to 1439
ClockTime addMinutes(ClockTime time, int minutes);  // wraps past midnight
void formatTime(ClockTime time, char* text, int size);   // "7:30 AM"; needs at least 9 characters

class TimeKeeper {
public:
  void begin();                       // start syncing the time
  bool isSet();                       // false until the time is known
  ClockTime now();                    // current time of day
  void setTime(long secondsSince1970);   // set the clock by hand, e.g. from a phone
  int minutesUntil(ClockTime target); // minutes from now until the next time it is `target`
};
