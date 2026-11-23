// Web: WiFi and the web page.
//
// Requests the page makes:
//   GET  /            the web page
//   GET  /api/status  time, next alarm, temperature, humidity
//   GET  /api/alarm   current alarm settings
//   POST /api/alarm   change alarm time, sound, volume
//   GET  /api/log     overnight readings
#pragma once

#include "alarm.h"
#include "climate.h"
#include "sleeplog.h"
#include "storage.h"

class Web {
public:
  bool begin(Alarm& alarm, Climate& climate, SleepLog& log, Storage& storage); // false if WiFi fails
  void update();        // call every loop; answers requests
  bool isConnected();
};
