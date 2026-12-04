// Alarms tests: several alarms at once.
// Run with: pio test -e native

#include <unity.h>
#include "alarms.h"

// 30-minute sunrise, 9-minute snooze.
AlarmSettings alarmAt(int hour, int minute) {
  return {{hour, minute}, true, 30, 9, TRACK_MORNING_JOY, 60};
}

void assertState(AlarmState expected, Alarms& alarms) {
  TEST_ASSERT_EQUAL((int)expected, (int)alarms.state());
}


void test_no_alarms_is_idle() {
  Alarms alarms;
  alarms.begin(nullptr, 0);
  alarms.update({7, 30});
  assertState(AlarmState::Idle, alarms);
  TEST_ASSERT_EQUAL(-1, alarms.activeIndex());
}

void test_each_alarm_rings_at_its_own_time() {
  AlarmSettings list[] = {alarmAt(7, 0), alarmAt(9, 0)};
  Alarms alarms;
  alarms.begin(list, 2);

  alarms.update({7, 0});
  TEST_ASSERT_TRUE(alarms.isRinging());
  TEST_ASSERT_EQUAL(0, alarms.activeIndex());
  alarms.stop();

  alarms.update({8, 0});
  alarms.update({9, 0});
  TEST_ASSERT_TRUE(alarms.isRinging());
  TEST_ASSERT_EQUAL(1, alarms.activeIndex());
}

void test_ringing_beats_another_alarms_sunrise() {
  AlarmSettings list[] = {alarmAt(7, 20), alarmAt(7, 0)};   // 7:20's sunrise is going when 7:00 rings
  Alarms alarms;
  alarms.begin(list, 2);

  alarms.update({7, 0});
  assertState(AlarmState::Ringing, alarms);
  TEST_ASSERT_EQUAL(1, alarms.activeIndex());
}

void test_stop_quiets_every_alarm_that_is_going() {
  AlarmSettings list[] = {alarmAt(7, 0), alarmAt(7, 20)};
  Alarms alarms;
  alarms.begin(list, 2);

  alarms.update({7, 0});
  alarms.stop();
  alarms.update({7, 20});
  assertState(AlarmState::Idle, alarms);
}

void test_turned_off_alarm_is_skipped() {
  AlarmSettings off = alarmAt(7, 0);
  off.enabled = false;
  AlarmSettings list[] = {off, alarmAt(8, 0)};
  Alarms alarms;
  alarms.begin(list, 2);

  alarms.update({7, 0});
  assertState(AlarmState::Idle, alarms);
}

void test_add_change_and_remove() {
  Alarms alarms;
  alarms.begin(nullptr, 0);
  TEST_ASSERT_EQUAL(0, alarms.add(alarmAt(6, 0)));
  TEST_ASSERT_EQUAL(1, alarms.add(alarmAt(7, 0)));

  alarms.change(1, alarmAt(7, 45));
  TEST_ASSERT_EQUAL(45, alarms.settings(1).time.minute);

  alarms.remove(0);
  TEST_ASSERT_EQUAL(1, alarms.count());
  TEST_ASSERT_EQUAL(7, alarms.settings(0).time.hour);
}

void test_list_holds_at_most_10() {
  Alarms alarms;
  alarms.begin(nullptr, 0);
  for (int i = 0; i < Alarms::MAX_ALARMS; i++) alarms.add(alarmAt(6, i));
  TEST_ASSERT_EQUAL(-1, alarms.add(alarmAt(9, 0)));
  TEST_ASSERT_EQUAL(Alarms::MAX_ALARMS, alarms.count());
}

void test_removing_a_ringing_alarm_quiets_it() {
  AlarmSettings list[] = {alarmAt(7, 0)};
  Alarms alarms;
  alarms.begin(list, 1);
  alarms.update({7, 0});
  alarms.remove(0);
  assertState(AlarmState::Idle, alarms);
}


void setUp() {}
void tearDown() {}

void test_test_alarm_rings_and_stops() {
  Alarms alarms;
  alarms.begin(nullptr, 0);

  alarms.ringTest(TRACK_DREAMCORE, 80);
  assertState(AlarmState::Ringing, alarms);
  TEST_ASSERT_EQUAL(Alarms::TEST_ALARM, alarms.activeIndex());
  TEST_ASSERT_EQUAL(TRACK_DREAMCORE, alarms.activeSettings().sound);
  TEST_ASSERT_EQUAL(0, alarms.count());   // not added to the list

  alarms.update({7, 30});                 // time passing doesn't end it
  assertState(AlarmState::Ringing, alarms);

  alarms.snooze();                        // a snooze just ends a test
  assertState(AlarmState::Idle, alarms);

  alarms.ringTest(TRACK_CHIME, 80);
  alarms.stop();
  assertState(AlarmState::Idle, alarms);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_no_alarms_is_idle);
  RUN_TEST(test_each_alarm_rings_at_its_own_time);
  RUN_TEST(test_ringing_beats_another_alarms_sunrise);
  RUN_TEST(test_stop_quiets_every_alarm_that_is_going);
  RUN_TEST(test_turned_off_alarm_is_skipped);
  RUN_TEST(test_add_change_and_remove);
  RUN_TEST(test_list_holds_at_most_10);
  RUN_TEST(test_removing_a_ringing_alarm_quiets_it);
  RUN_TEST(test_test_alarm_rings_and_stops);
  return UNITY_END();
}
