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

void test_add_minutes_across_midnight() {
  ClockTime later = addMinutes({23, 55}, 9);
  TEST_ASSERT_EQUAL(0, later.hour);
  TEST_ASSERT_EQUAL(4, later.minute);
}

void test_format_morning_noon_and_midnight() {
  char text[9];
  formatTime({7, 5}, text, sizeof(text));
  TEST_ASSERT_EQUAL_STRING("7:05 AM", text);
  formatTime({12, 10}, text, sizeof(text));
  TEST_ASSERT_EQUAL_STRING("12:10 PM", text);
  formatTime({0, 0}, text, sizeof(text));
  TEST_ASSERT_EQUAL_STRING("12:00 AM", text);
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
  RUN_TEST(test_add_minutes_across_midnight);
  RUN_TEST(test_format_morning_noon_and_midnight);
  return UNITY_END();
}
