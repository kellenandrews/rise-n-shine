// TimeKeeper: knows what time it is (synced over WiFi).
#pragma once

// A time of day, 24-hour. 7:30 AM is {7, 30}.
struct ClockTime {
  int hour;
  int minute;
};

class TimeKeeper {
public:
  void begin();                       // start syncing the time
  bool isSet();                       // false until the first sync succeeds
  ClockTime now();                    // current time of day
  int minutesUntil(ClockTime target); // minutes from now until the next time it is `target`
};
