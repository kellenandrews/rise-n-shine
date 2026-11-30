#include "alarm.h"

const int MINUTES_PER_DAY = 24 * 60;

static int minutesBetween(ClockTime from, ClockTime to) {
  int fromMinutes = from.hour * 60 + from.minute;
  int toMinutes = to.hour * 60 + to.minute;
  return (toMinutes - fromMinutes + MINUTES_PER_DAY) % MINUTES_PER_DAY;
}


void Alarm::begin(AlarmSettings settings) {
  current = settings;
  currentState = AlarmState::Idle;
  doneForToday = false;
}

void Alarm::update(ClockTime now) {
  latestTime = now;

  if (!current.enabled) {
    currentState = AlarmState::Idle;
    return;
  }

  int minutesLeft = minutesBetween(now, current.time);
  bool alarmTime = minutesLeft == 0;
  bool inSunriseWindow = minutesLeft <= current.sunriseMinutes;

  if (doneForToday) {
    if (!inSunriseWindow) doneForToday = false;
    return;
  }

  switch (currentState) {
    case AlarmState::Idle:
      if (alarmTime) currentState = AlarmState::Ringing;
      else if (inSunriseWindow) currentState = AlarmState::Sunrise;
      break;

    case AlarmState::Sunrise:
      if (alarmTime || !inSunriseWindow) currentState = AlarmState::Ringing;
      break;

    case AlarmState::Ringing:
      break;

    case AlarmState::Snoozed:
      if (minutesBetween(snoozedAt, now) >= current.snoozeMinutes) {
        currentState = AlarmState::Ringing;
      }
      break;
  }
}

AlarmState Alarm::state() {
  return currentState;
}

bool Alarm::isRinging() {
  return currentState == AlarmState::Ringing;
}

float Alarm::sunriseProgress() {
  switch (currentState) {
    case AlarmState::Sunrise: {
      if (current.sunriseMinutes <= 0) return 1.0f;
      int minutesLeft = minutesBetween(latestTime, current.time);
      return 1.0f - (float)minutesLeft / current.sunriseMinutes;
    }
    case AlarmState::Ringing:
    case AlarmState::Snoozed:
      return 1.0f;
    default:
      return 0.0f;
  }
}

void Alarm::snooze() {
  if (currentState != AlarmState::Ringing) return;
  snoozedAt = latestTime;
  currentState = AlarmState::Snoozed;
}

void Alarm::stop() {
  if (currentState == AlarmState::Idle) return;
  currentState = AlarmState::Idle;
  doneForToday = true;
}

AlarmSettings Alarm::settings() {
  return current;
}

void Alarm::setSettings(AlarmSettings settings) {
  bool timeChanged = minutesBetween(current.time, settings.time) != 0;
  bool switchedOnOrOff = current.enabled != settings.enabled;
  current = settings;

  if (timeChanged || switchedOnOrOff) {
    currentState = AlarmState::Idle;
    doneForToday = false;
  }
}
