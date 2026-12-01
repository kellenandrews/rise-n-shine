#include <unity.h>
#include "timekeeper.h"

void test_same_time_is_0_minutes() {
  TEST_ASSERT_EQUAL(0, minutesBetween({7, 30}, {7, 30}));
}

void test_later_the_same_day() {
  TEST_ASSERT_EQUAL(30, minutesBetween({7, 0}, {7, 30}));
  TEST_ASSERT_EQUAL(90, minutesBetween({6, 45}, {8, 15}));
}

void test_across_midnight() {
  TEST_ASSERT_EQUAL(20, minutesBetween({23, 50}, {0, 10}));
  TEST_ASSERT_EQUAL(1, minutesBetween({23, 59}, {0, 0}));
}

void test_a_minute_ago_is_almost_a_day_away() {
  TEST_ASSERT_EQUAL(1439, minutesBetween({7, 31}, {7, 30}));
}

void test_bedtime_to_alarm() {
  TEST_ASSERT_EQUAL(8 * 60, minutesBetween({23, 30}, {7, 30}));
}

void setUp() {}
void tearDown() {}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_same_time_is_0_minutes);
  RUN_TEST(test_later_the_same_day);
  RUN_TEST(test_across_midnight);
  RUN_TEST(test_a_minute_ago_is_almost_a_day_away);
  RUN_TEST(test_bedtime_to_alarm);
  return UNITY_END();
}
