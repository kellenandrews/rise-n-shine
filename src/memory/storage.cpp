#include "storage.h"

void Storage::begin() {
  flash.begin("risenshine");
}

void Storage::loadAlarms(Alarms& alarms) {
  AlarmSettings list[Alarms::MAX_ALARMS];
  int count = 0;

  if (flash.isKey("count")) {
    count = constrain(flash.getInt("count"), 0, Alarms::MAX_ALARMS);
    if (count > 0) flash.getBytes("alarms", list, count * sizeof(AlarmSettings));
  } else if (loadOldSingleAlarm(list[0])) {
    count = 1;   // from before there could be more than one alarm
  }
  alarms.begin(list, count);
}

void Storage::saveAlarms(Alarms& alarms) {
  AlarmSettings list[Alarms::MAX_ALARMS];
  for (int i = 0; i < alarms.count(); i++) {
    list[i] = alarms.settings(i);
  }
  flash.putInt("count", alarms.count());
  if (alarms.count() > 0) flash.putBytes("alarms", list, alarms.count() * sizeof(AlarmSettings));
}

bool Storage::loadOldSingleAlarm(AlarmSettings& settings) {
  if (!flash.isKey("hour")) return false;
  settings.time.hour      = flash.getInt("hour");
  settings.time.minute    = flash.getInt("minute");
  settings.enabled        = flash.getBool("enabled");
  settings.sunriseMinutes = flash.getInt("sunrise");
  settings.snoozeMinutes  = flash.getInt("snooze");
  settings.sound          = (Track)flash.getInt("sound");
  settings.volumePercent  = flash.getInt("volume");
  return true;
}
