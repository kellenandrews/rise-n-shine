#include <Arduino.h>
#include <sys/time.h>
#include <time.h>
#include "timekeeper.h"

const char* EASTERN_TIME = "EST5EDT,M3.2.0,M11.1.0";
const time_t JANUARY_2024 = 1704067200;

void TimeKeeper::begin() {
  configTzTime(EASTERN_TIME, "pool.ntp.org", "time.nist.gov");
}

bool TimeKeeper::isSet() {
  return time(nullptr) > JANUARY_2024;
}

ClockTime TimeKeeper::now() {
  time_t seconds = time(nullptr);
  struct tm local;
  localtime_r(&seconds, &local);
  return {local.tm_hour, local.tm_min};
}

void TimeKeeper::setTime(long secondsSince1970) {
  struct timeval newTime = {secondsSince1970, 0};
  settimeofday(&newTime, nullptr);
}

int TimeKeeper::minutesUntil(ClockTime target) {
  return minutesBetween(now(), target);
}
