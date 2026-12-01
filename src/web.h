// Web: WiFi and the web page.
//
// Requests the page makes:
//   GET  /            the web page
//   GET  /api/status  time, alarm state, newest temperature and humidity
//   GET  /api/alarm   current alarm settings
//   POST /api/alarm   change alarm time, sound, volume
//   GET  /api/log     overnight readings
//   POST /api/time    set the clock from the phone's time
#pragma once

#include <WebServer.h>
#include "alarm.h"
#include "sleeplog.h"
#include "storage.h"
#include "timekeeper.h"

class Web {
public:
  bool begin(Alarm& alarm, SleepLog& log, Storage& storage, TimeKeeper& timeKeeper);
  void update();        // call every loop; answers requests
  bool isConnected();   // true when on home WiFi, false when running its own network

private:
  WebServer server{80};
  Alarm* alarm = nullptr;
  SleepLog* log = nullptr;
  Storage* storage = nullptr;
  TimeKeeper* timeKeeper = nullptr;

  bool joinHomeWifi();
  void startOwnWifi();
  void addRoutes();

  void sendStatus();
  void sendAlarm();
  void saveAlarm();
  void sendLog();
  void setTimeFromPhone();
};
