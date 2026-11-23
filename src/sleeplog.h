// SleepLog: temperature and humidity readings saved overnight.
#pragma once

#include "timekeeper.h"

struct ClimateReading {
  ClockTime at;
  float temperatureF;
  float humidity;
};

class SleepLog {
public:
  void begin();
  void record(ClimateReading reading);   // add one reading
  int count();                           // how many readings are stored
  ClimateReading get(int index);         // 0 is the oldest
  void clear();                          // start a new night
};
