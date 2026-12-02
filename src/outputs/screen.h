// Screen: OLED display.
#pragma once

#include "timekeeper.h"

class Screen {
public:
  void begin();
  void showClock(ClockTime now, ClockTime nextAlarm, bool alarmEnabled);
  void showClimate(float temperatureF, float humidity);
  void showMessage(const char* text);   // e.g. "Snoozed", "No WiFi"
  void setDim(bool dim);                // lower contrast for a dark room
};
