#include "alarms.h"

// Higher number = further along. Used to pick which alarm the clock follows.
static int urgency(AlarmState state) {
  switch (state) {
    case AlarmState::Ringing: return 3;
    case AlarmState::Snoozed: return 2;
    case AlarmState::Sunrise: return 1;
    default:                  return 0;
  }
}

void Alarms::begin(const AlarmSettings* list, int count) {
  stored = 0;
  for (int i = 0; i < count && i < MAX_ALARMS; i++) {
    add(list[i]);
  }
}

void Alarms::update(ClockTime now) {
  for (int i = 0; i < stored; i++) {
    alarms[i].update(now);
  }
}

int Alarms::count() {
  return stored;
}

AlarmSettings Alarms::settings(int index) {
  if (index == TEST_ALARM) return testAlarm.settings();
  if (!isValid(index)) return {};
  return alarms[index].settings();
}

int Alarms::add(AlarmSettings settings) {
  if (stored == MAX_ALARMS) return -1;
  alarms[stored] = Alarm();
  alarms[stored].begin(settings);
  stored++;
  return stored - 1;
}

void Alarms::change(int index, AlarmSettings settings) {
  if (!isValid(index)) return;
  alarms[index].setSettings(settings);
}

void Alarms::remove(int index) {
  if (!isValid(index)) return;
  for (int i = index; i < stored - 1; i++) {
    alarms[i] = alarms[i + 1];
  }
  stored--;
}

int Alarms::activeIndex() {
  int active = -1;
  int mostUrgent = 0;
  for (int i = 0; i < stored; i++) {
    int thisOne = urgency(alarms[i].state());
    if (thisOne > mostUrgent) {
      active = i;
      mostUrgent = thisOne;
    }
  }
  if (urgency(testAlarm.state()) > mostUrgent) active = TEST_ALARM;
  return active;
}

AlarmState Alarms::state() {
  int active = activeIndex();
  if (active == -1) return AlarmState::Idle;
  if (active == TEST_ALARM) return testAlarm.state();
  return alarms[active].state();
}

bool Alarms::isRinging() {
  return state() == AlarmState::Ringing;
}

float Alarms::sunriseProgress() {
  float brightest = 0;
  for (int i = 0; i < stored; i++) {
    float progress = alarms[i].sunriseProgress();
    if (progress > brightest) brightest = progress;
  }
  return brightest;
}

AlarmSettings Alarms::activeSettings() {
  return settings(activeIndex());
}

void Alarms::snooze() {
  for (int i = 0; i < stored; i++) {
    alarms[i].snooze();
  }
  testAlarm.stop();
}

void Alarms::stop() {
  for (int i = 0; i < stored; i++) {
    alarms[i].stop();
  }
  testAlarm.stop();
}

void Alarms::ringTest(Track sound, int volumePercent) {
  AlarmSettings test = {};
  test.sound = sound;
  test.volumePercent = volumePercent;
  test.snoozeMinutes = 0;
  testAlarm.begin(test);
  testAlarm.ringNow();
}

bool Alarms::isValid(int index) {
  return index >= 0 && index < stored;
}
