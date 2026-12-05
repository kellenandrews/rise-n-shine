// Web: WiFi and the web page.
//
// Requests the page makes:
//   GET  /            the web page
//   GET  /api/status  time, alarm state, which alarm is going, newest temperature and humidity
//   GET  /api/alarms         the list of alarms
//   POST /api/alarms         add an alarm, or change one (field "id"; -1 adds)
//   POST /api/alarms/delete  delete an alarm (field "id")
//   GET  /api/log     overnight readings
//   POST /api/time    set the clock from the phone's time
//   POST /api/sleep          play a sleep sound all night (fields "track", "volume")
//   POST /api/sleep/stop     stop the sleep sound
//   POST /api/snooze  snooze the ringing alarm
//   POST /api/stop    stop the alarm that is going
//   POST /api/test-alarm     ring a test alarm in 10 seconds (fields "sound", "volume")
#pragma once

#include <WebServer.h>
#include "alarms.h"
#include "sleeplog.h"
#include "sleepsounds.h"
#include "sound.h"
#include "storage.h"
#include "timekeeper.h"

// Prints the settings over serial, e.g. "Alarm saved: 7:30 AM, on, 30 min sunrise, ..."
void printAlarm(const char* label, AlarmSettings settings);

class Web {
public:
  bool begin(Alarms& alarms, SleepLog& log, Sound& sound, SleepSounds& sleepSounds,
             Storage& storage, TimeKeeper& timeKeeper);
  void update();        // call every loop; answers requests
  bool isConnected();   // true when on home WiFi, false when running its own network

private:
  WebServer server{80};
  Alarms* alarms = nullptr;
  SleepLog* log = nullptr;
  Sound* sound = nullptr;
  SleepSounds* sleepSounds = nullptr;
  Storage* storage = nullptr;
  TimeKeeper* timeKeeper = nullptr;

  // The test alarm waits here for its 10 seconds.
  bool testWaiting = false;
  unsigned long testRingsAt = 0;
  Track testSound = TRACK_MORNING_JOY;
  int testVolume = 80;

  bool joinHomeWifi();
  void printNetworksInRange();
  void startOwnWifi();
  void addRoutes();

  void sendStatus();
  void sendAlarms();
  void saveAlarm();
  void deleteAlarm();
  void sendLog();
  void setTimeFromPhone();
  void startSleepSound();
  void stopSleepSound();
  void snoozeFromPhone();
  void stopFromPhone();
  void startTestAlarm();
  void ringTestAlarmWhenDue();
};
