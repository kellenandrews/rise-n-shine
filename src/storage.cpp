#include "storage.h"

const AlarmSettings DEFAULT_ALARM = {{7, 30}, false, 30, 9, TRACK_ALARM, 60};

void Storage::begin() {
  flash.begin("risenshine");
}

AlarmSettings Storage::loadAlarm() {
  AlarmSettings settings;
  settings.time.hour     = flash.getInt("hour",    DEFAULT_ALARM.time.hour);
  settings.time.minute   = flash.getInt("minute",  DEFAULT_ALARM.time.minute);
  settings.enabled       = flash.getBool("enabled", DEFAULT_ALARM.enabled);
  settings.sunriseMinutes = flash.getInt("sunrise", DEFAULT_ALARM.sunriseMinutes);
  settings.snoozeMinutes = flash.getInt("snooze",  DEFAULT_ALARM.snoozeMinutes);
  settings.sound         = (Track)flash.getInt("sound", DEFAULT_ALARM.sound);
  settings.volumePercent = flash.getInt("volume",  DEFAULT_ALARM.volumePercent);
  return settings;
}

void Storage::saveAlarm(const AlarmSettings& settings) {
  flash.putInt("hour",    settings.time.hour);
  flash.putInt("minute",  settings.time.minute);
  flash.putBool("enabled", settings.enabled);
  flash.putInt("sunrise", settings.sunriseMinutes);
  flash.putInt("snooze",  settings.snoozeMinutes);
  flash.putInt("sound",   settings.sound);
  flash.putInt("volume",  settings.volumePercent);
}
