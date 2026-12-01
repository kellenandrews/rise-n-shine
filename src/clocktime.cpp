#include "timekeeper.h"

const int MINUTES_PER_DAY = 24 * 60;

int minutesBetween(ClockTime from, ClockTime to) {
  int fromMinutes = from.hour * 60 + from.minute;
  int toMinutes = to.hour * 60 + to.minute;
  return (toMinutes - fromMinutes + MINUTES_PER_DAY) % MINUTES_PER_DAY;
}
