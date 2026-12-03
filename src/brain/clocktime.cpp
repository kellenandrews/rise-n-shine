#include <stdio.h>
#include "timekeeper.h"

const int MINUTES_PER_DAY = 24 * 60;

int minutesBetween(ClockTime from, ClockTime to) {
  int fromMinutes = from.hour * 60 + from.minute;
  int toMinutes = to.hour * 60 + to.minute;
  return (toMinutes - fromMinutes + MINUTES_PER_DAY) % MINUTES_PER_DAY;
}

ClockTime addMinutes(ClockTime time, int minutes) {
  int total = (time.hour * 60 + time.minute + minutes) % MINUTES_PER_DAY;
  if (total < 0) total += MINUTES_PER_DAY;
  return {total / 60, total % 60};
}

void formatTime(ClockTime time, char* text, int size) {
  int hour12 = time.hour % 12 == 0 ? 12 : time.hour % 12;
  const char* amPm = time.hour < 12 ? "AM" : "PM";
  snprintf(text, size, "%d:%02d %s", hour12, time.minute, amPm);
}
