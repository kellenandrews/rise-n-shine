// Storage: keeps settings through a power loss (ESP32 flash).
#pragma once

#include <Preferences.h>
#include "alarm.h"

class Storage {
public:
  void begin();
  AlarmSettings loadAlarm();                     // saved settings, or defaults on first run
  void saveAlarm(const AlarmSettings& settings);

private:
  Preferences flash;
};
