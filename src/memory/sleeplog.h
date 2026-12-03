// SleepLog: the last 12 hours of temperature and humidity, one reading every 10 minutes.
#pragma once

#include "timekeeper.h"

struct ClimateReading {
  ClockTime at;
  float temperatureF;
  float humidity;
};

class SleepLog {
public:
  static const int CAPACITY = 72;        // 12 hours x 6 readings an hour

  void begin();
  void record(ClimateReading reading);   // add one reading; the oldest drops off when full
  int count();                           // how many readings are stored
  ClimateReading get(int index);         // 0 is the oldest
  void clear();

private:
  ClimateReading readings[CAPACITY];
  int oldest = 0;
  int stored = 0;
};
