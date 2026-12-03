#include "sleeplog.h"

void SleepLog::begin() {
  clear();
}

void SleepLog::record(ClimateReading reading) {
  int nextSlot = (oldest + stored) % CAPACITY;
  readings[nextSlot] = reading;

  if (stored < CAPACITY) {
    stored++;
  } else {
    oldest = (oldest + 1) % CAPACITY;
  }
}

int SleepLog::count() {
  return stored;
}

ClimateReading SleepLog::get(int index) {
  return readings[(oldest + index) % CAPACITY];
}

void SleepLog::clear() {
  oldest = 0;
  stored = 0;
}
