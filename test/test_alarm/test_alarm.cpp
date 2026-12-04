// Alarm tests. Each test plays out one morning with a fake clock.
// Run with: pio test -e native

#include <unity.h>
#include "alarm.h"

// The usual setup: 7:30 alarm, 30-minute sunrise, 9-minute snooze.
AlarmSettings alarmAt(int hour, int minute) {
  return {{hour, minute}, true, 30, 9, TRACK_MORNING_JOY, 60};
}

// The real loop calls update() many times every minute, so do the same here.
void runMinute(Alarm& alarm, ClockTime time) {
  for (int i = 0; i < 3; i++) alarm.update(time);
}

void assertState(AlarmState expected, Alarm& alarm) {
  TEST_ASSERT_EQUAL((int)expected, (int)alarm.state());
}


// ---------- a normal morning ----------

void test_quiet_before_the_sunrise() {
  Alarm alarm;
  alarm.begin(alarmAt(7, 30));
  alarm.update({6, 59});
  assertState(AlarmState::Idle, alarm);
  TEST_ASSERT_EQUAL_FLOAT(0.0, alarm.sunriseProgress());
}

void test_sunrise_starts_30_minutes_early() {
  Alarm alarm;
  alarm.begin(alarmAt(7, 30));
  alarm.update({7, 0});
  assertState(AlarmState::Sunrise, alarm);
  TEST_ASSERT_EQUAL_FLOAT(0.0, alarm.sunriseProgress());
}

void test_sunrise_is_halfway_at_7_15() {
  Alarm alarm;
  alarm.begin(alarmAt(7, 30));
  alarm.update({7, 15});
  TEST_ASSERT_EQUAL_FLOAT(0.5, alarm.sunriseProgress());
}

void test_rings_at_the_alarm_time() {
  Alarm alarm;
  alarm.begin(alarmAt(7, 30));
  alarm.update({7, 29});
  alarm.update({7, 30});
  TEST_ASSERT_TRUE(alarm.isRinging());
  TEST_ASSERT_EQUAL_FLOAT(1.0, alarm.sunriseProgress());
}

void test_keeps_ringing_until_someone_acts() {
  Alarm alarm;
  alarm.begin(alarmAt(7, 30));
  alarm.update({7, 30});
  alarm.update({7, 45});
  TEST_ASSERT_TRUE(alarm.isRinging());
}

// ---------- snooze ----------

void test_snooze_rings_again_after_9_minutes() {
  Alarm alarm;
  alarm.begin(alarmAt(7, 30));
  alarm.update({7, 30});
  alarm.snooze();

  alarm.update({7, 38});
  assertState(AlarmState::Snoozed, alarm);
  TEST_ASSERT_EQUAL_FLOAT(1.0, alarm.sunriseProgress());   // light stays on

  alarm.update({7, 39});
  TEST_ASSERT_TRUE(alarm.isRinging());
}

void test_snooze_does_nothing_during_the_sunrise() {
  Alarm alarm;
  alarm.begin(alarmAt(7, 30));
  alarm.update({7, 10});
  alarm.snooze();
  assertState(AlarmState::Sunrise, alarm);
}

// ---------- stop ----------

void test_stop_stays_quiet_for_the_rest_of_that_minute() {
  Alarm alarm;
  alarm.begin(alarmAt(7, 30));
  alarm.update({7, 30});
  alarm.stop();

  runMinute(alarm, {7, 30});   // still 7:30: must not ring again
  assertState(AlarmState::Idle, alarm);
  runMinute(alarm, {7, 31});
  assertState(AlarmState::Idle, alarm);
}

void test_stop_after_snoozing() {
  Alarm alarm;
  alarm.begin(alarmAt(7, 30));
  alarm.update({7, 30});
  alarm.snooze();
  alarm.stop();
  runMinute(alarm, {7, 39});   // the snooze would have ended here
  assertState(AlarmState::Idle, alarm);
}

void test_getting_up_during_the_sunrise_cancels_the_alarm() {
  Alarm alarm;
  alarm.begin(alarmAt(7, 30));
  alarm.update({7, 10});
  alarm.stop();

  runMinute(alarm, {7, 20});
  runMinute(alarm, {7, 30});
  assertState(AlarmState::Idle, alarm);
}

void test_rings_again_the_next_morning() {
  Alarm alarm;
  alarm.begin(alarmAt(7, 30));
  alarm.update({7, 30});
  alarm.stop();

  alarm.update({12, 0});
  alarm.update({7, 0});
  assertState(AlarmState::Sunrise, alarm);
  alarm.update({7, 30});
  TEST_ASSERT_TRUE(alarm.isRinging());
}

// ---------- around midnight ----------

void test_sunrise_that_starts_before_midnight() {
  Alarm alarm;
  alarm.begin(alarmAt(0, 10));   // 12:10 AM, so the sunrise starts at 11:40 PM

  alarm.update({23, 39});
  assertState(AlarmState::Idle, alarm);
  alarm.update({23, 40});
  assertState(AlarmState::Sunrise, alarm);
  alarm.update({23, 55});
  TEST_ASSERT_EQUAL_FLOAT(0.5, alarm.sunriseProgress());
  alarm.update({0, 10});
  TEST_ASSERT_TRUE(alarm.isRinging());
}

void test_snooze_across_midnight() {
  Alarm alarm;
  alarm.begin(alarmAt(23, 55));
  alarm.update({23, 55});
  alarm.snooze();

  alarm.update({0, 3});
  assertState(AlarmState::Snoozed, alarm);
  alarm.update({0, 4});
  TEST_ASSERT_TRUE(alarm.isRinging());
}

// ---------- settings ----------

void test_turned_off_alarm_never_rings() {
  AlarmSettings settings = alarmAt(7, 30);
  settings.enabled = false;
  Alarm alarm;
  alarm.begin(settings);

  alarm.update({7, 15});
  alarm.update({7, 30});
  assertState(AlarmState::Idle, alarm);
}

void test_no_sunrise_when_sunrise_is_0_minutes() {
  AlarmSettings settings = alarmAt(7, 30);
  settings.sunriseMinutes = 0;
  Alarm alarm;
  alarm.begin(settings);

  alarm.update({7, 29});
  assertState(AlarmState::Idle, alarm);
  alarm.update({7, 30});
  TEST_ASSERT_TRUE(alarm.isRinging());
}

void test_changing_the_volume_keeps_it_ringing() {
  Alarm alarm;
  alarm.begin(alarmAt(7, 30));
  alarm.update({7, 30});

  AlarmSettings louder = alarm.settings();
  louder.volumePercent = 90;
  alarm.setSettings(louder);
  TEST_ASSERT_TRUE(alarm.isRinging());
}

void test_changing_the_alarm_time_starts_fresh() {
  Alarm alarm;
  alarm.begin(alarmAt(7, 30));
  alarm.update({7, 30});

  alarm.setSettings(alarmAt(8, 0));
  alarm.update({7, 31});
  assertState(AlarmState::Sunrise, alarm);   // now 29 minutes before 8:00
}


void setUp() {}
void tearDown() {}

int main() {
  UNITY_BEGIN();

  RUN_TEST(test_quiet_before_the_sunrise);
  RUN_TEST(test_sunrise_starts_30_minutes_early);
  RUN_TEST(test_sunrise_is_halfway_at_7_15);
  RUN_TEST(test_rings_at_the_alarm_time);
  RUN_TEST(test_keeps_ringing_until_someone_acts);

  RUN_TEST(test_snooze_rings_again_after_9_minutes);
  RUN_TEST(test_snooze_does_nothing_during_the_sunrise);

  RUN_TEST(test_stop_stays_quiet_for_the_rest_of_that_minute);
  RUN_TEST(test_stop_after_snoozing);
  RUN_TEST(test_getting_up_during_the_sunrise_cancels_the_alarm);
  RUN_TEST(test_rings_again_the_next_morning);

  RUN_TEST(test_sunrise_that_starts_before_midnight);
  RUN_TEST(test_snooze_across_midnight);

  RUN_TEST(test_turned_off_alarm_never_rings);
  RUN_TEST(test_no_sunrise_when_sunrise_is_0_minutes);
  RUN_TEST(test_changing_the_volume_keeps_it_ringing);
  RUN_TEST(test_changing_the_alarm_time_starts_fresh);

  return UNITY_END();
}
