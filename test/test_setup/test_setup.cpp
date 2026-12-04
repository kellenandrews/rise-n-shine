// Checks that the laptop test build works: the clock's headers compile
// on a computer, and Unity runs a test.
#include <unity.h>
#include "alarm.h"

void test_alarm_settings_hold_a_time() {
  AlarmSettings settings = {{7, 30}, true, 30, 9, TRACK_MORNING_JOY, 60};

  TEST_ASSERT_EQUAL(7, settings.time.hour);
  TEST_ASSERT_EQUAL(30, settings.time.minute);
  TEST_ASSERT_EQUAL(30, settings.sunriseMinutes);
}

void setUp() {}
void tearDown() {}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_alarm_settings_hold_a_time);
  return UNITY_END();
}
