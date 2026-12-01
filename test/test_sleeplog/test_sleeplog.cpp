#include <unity.h>
#include "sleeplog.h"

ClimateReading readingAt(int hour, int minute, float temperatureF) {
  return {{hour, minute}, temperatureF, 40};
}

void test_starts_empty() {
  SleepLog log;
  log.begin();
  TEST_ASSERT_EQUAL(0, log.count());
}

void test_keeps_readings_in_order() {
  SleepLog log;
  log.begin();
  log.record(readingAt(23, 0, 70));
  log.record(readingAt(23, 10, 69));

  TEST_ASSERT_EQUAL(2, log.count());
  TEST_ASSERT_EQUAL(23, log.get(0).at.hour);
  TEST_ASSERT_EQUAL(0, log.get(0).at.minute);
  TEST_ASSERT_EQUAL_FLOAT(69, log.get(1).temperatureF);
}

void test_oldest_drops_off_when_full() {
  SleepLog log;
  log.begin();
  for (int i = 0; i < SleepLog::CAPACITY + 2; i++) {
    log.record(readingAt(0, 0, i));
  }

  TEST_ASSERT_EQUAL(SleepLog::CAPACITY, log.count());
  TEST_ASSERT_EQUAL_FLOAT(2, log.get(0).temperatureF);
  TEST_ASSERT_EQUAL_FLOAT(SleepLog::CAPACITY + 1, log.get(SleepLog::CAPACITY - 1).temperatureF);
}

void test_clear_empties_it() {
  SleepLog log;
  log.begin();
  log.record(readingAt(23, 0, 70));
  log.clear();
  TEST_ASSERT_EQUAL(0, log.count());

  log.record(readingAt(1, 0, 65));
  TEST_ASSERT_EQUAL_FLOAT(65, log.get(0).temperatureF);
}

void setUp() {}
void tearDown() {}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_starts_empty);
  RUN_TEST(test_keeps_readings_in_order);
  RUN_TEST(test_oldest_drops_off_when_full);
  RUN_TEST(test_clear_empties_it);
  return UNITY_END();
}
