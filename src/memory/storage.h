// Storage: keeps the alarms through a power loss (ESP32 flash).
#pragma once

#include <Preferences.h>
#include "alarms.h"

class Storage {
public:
  void begin();
  void loadAlarms(Alarms& alarms);   // the saved list, or an empty one on first run
  void saveAlarms(Alarms& alarms);

private:
  Preferences flash;

  bool loadOldSingleAlarm(AlarmSettings& settings);
};
