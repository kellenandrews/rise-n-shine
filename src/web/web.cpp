#include <WiFi.h>
#include <ESPmDNS.h>
#include "web.h"
#include "web_page.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#define WIFI_NAME     ""
#define WIFI_PASSWORD ""
#endif

const char* OWN_NETWORK_NAME = "Rise N Shine";
const char* ADDRESS_NAME = "risenshine";
const unsigned long WIFI_WAIT_MS = 10000;

static const char* stateName(AlarmState state) {
  switch (state) {
    case AlarmState::Sunrise: return "Sunrise";
    case AlarmState::Ringing: return "Ringing";
    case AlarmState::Snoozed: return "Snoozed";
    default:                  return "Idle";
  }
}

void printAlarm(const char* label, AlarmSettings settings) {
  char time[9];
  formatTime(settings.time, time, sizeof(time));
  Serial.printf("%s: %s, %s, %d min sunrise, %d min snooze, %s sound at %d%%\n",
                label, time, settings.enabled ? "on" : "off",
                settings.sunriseMinutes, settings.snoozeMinutes,
                trackName(settings.sound), settings.volumePercent);
}


bool Web::begin(Alarms& alarms, SleepLog& log, Sound& sound, SleepSounds& sleepSounds,
                Storage& storage, TimeKeeper& timeKeeper) {
  this->alarms = &alarms;
  this->log = &log;
  this->sound = &sound;
  this->sleepSounds = &sleepSounds;
  this->storage = &storage;
  this->timeKeeper = &timeKeeper;

  bool joined = joinHomeWifi();
  if (!joined) startOwnWifi();

  MDNS.begin(ADDRESS_NAME);
  addRoutes();
  server.begin();
  return joined;
}

void Web::update() {
  server.handleClient();
  ringTestAlarmWhenDue();
}

bool Web::isConnected() {
  return WiFi.status() == WL_CONNECTED;
}


bool Web::joinHomeWifi() {
  if (strlen(WIFI_NAME) == 0) return false;

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  Serial.printf("Joining WiFi \"%s\"", WIFI_NAME);

  unsigned long startedAt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startedAt < WIFI_WAIT_MS) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();

  if (!isConnected()) {
    Serial.println("Could not join WiFi.");
    printNetworksInRange();
    return false;
  }
  Serial.printf("Page: http://%s.local  or  http://%s\n", ADDRESS_NAME, WiFi.localIP().toString().c_str());
  return true;
}

// Shows the exact names to put in secrets.h. The ESP32 only sees 2.4 GHz networks.
void Web::printNetworksInRange() {
  int found = WiFi.scanNetworks();
  Serial.printf("WiFi networks the clock can see (%d):\n", found);
  for (int i = 0; i < found; i++) {
    Serial.printf("  \"%s\"\n", WiFi.SSID(i).c_str());
  }
  WiFi.scanDelete();
}

void Web::startOwnWifi() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(OWN_NETWORK_NAME);
  Serial.printf("Join the WiFi \"%s\", then open http://%s\n",
                OWN_NETWORK_NAME, WiFi.softAPIP().toString().c_str());
}

void Web::addRoutes() {
  server.on("/", HTTP_GET, [this]() { server.send_P(200, "text/html", WEB_PAGE); });
  server.on("/api/status", HTTP_GET, [this]() { sendStatus(); });
  server.on("/api/alarms", HTTP_GET, [this]() { sendAlarms(); });
  server.on("/api/alarms", HTTP_POST, [this]() { saveAlarm(); });
  server.on("/api/alarms/delete", HTTP_POST, [this]() { deleteAlarm(); });
  server.on("/api/log", HTTP_GET, [this]() { sendLog(); });
  server.on("/api/time", HTTP_POST, [this]() { setTimeFromPhone(); });
  server.on("/api/sleep", HTTP_POST, [this]() { startSleepSound(); });
  server.on("/api/sleep/stop", HTTP_POST, [this]() { stopSleepSound(); });
  server.on("/api/snooze", HTTP_POST, [this]() { snoozeFromPhone(); });
  server.on("/api/stop", HTTP_POST, [this]() { stopFromPhone(); });
  server.on("/api/test-alarm", HTTP_POST, [this]() { startTestAlarm(); });
  server.onNotFound([this]() { server.send(404, "text/plain", "Not found"); });
}


void Web::sendStatus() {
  ClockTime now = timeKeeper->now();
  bool hasClimate = log->count() > 0;
  ClimateReading newest = hasClimate ? log->get(log->count() - 1) : ClimateReading{};
  Track playing = sound->playingTrack();
  int sleepTrack = isSleepTrack(playing) ? playing : 0;

  char json[350];
  snprintf(json, sizeof(json),
           "{\"timeSet\":%s,\"hour\":%d,\"minute\":%d,\"state\":\"%s\",\"active\":%d,\"testing\":%s,"
           "\"sleepTrack\":%d,\"sleepSoundsWork\":%s,"
           "\"hasClimate\":%s,\"temperatureF\":%.1f,\"humidity\":%.1f}",
           timeKeeper->isSet() ? "true" : "false", now.hour, now.minute,
           stateName(alarms->state()), alarms->activeIndex(),
           alarms->activeIndex() == Alarms::TEST_ALARM ? "true" : "false",
           sleepTrack, sound->usingBuzzer() ? "false" : "true",
           hasClimate ? "true" : "false",
           newest.temperatureF, newest.humidity);
  server.send(200, "application/json", json);
}

void Web::sendAlarms() {
  String json = "[";
  for (int i = 0; i < alarms->count(); i++) {
    AlarmSettings settings = alarms->settings(i);
    char row[200];
    snprintf(row, sizeof(row),
             "%s{\"hour\":%d,\"minute\":%d,\"enabled\":%s,\"sunriseMinutes\":%d,"
             "\"snoozeMinutes\":%d,\"sound\":%d,\"volume\":%d}",
             i == 0 ? "" : ",", settings.time.hour, settings.time.minute, settings.enabled ? "true" : "false",
             settings.sunriseMinutes, settings.snoozeMinutes, settings.sound, settings.volumePercent);
    json += row;
  }
  json += "]";
  server.send(200, "application/json", json);
}

void Web::saveAlarm() {
  AlarmSettings settings;
  settings.time.hour      = constrain(server.arg("hour").toInt(), 0, 23);
  settings.time.minute    = constrain(server.arg("minute").toInt(), 0, 59);
  settings.enabled        = server.arg("enabled") == "1";
  settings.sunriseMinutes = constrain(server.arg("sunriseMinutes").toInt(), 0, 60);
  settings.snoozeMinutes  = constrain(server.arg("snoozeMinutes").toInt(), 1, 30);
  int sound               = server.arg("sound").toInt();
  settings.sound          = isAlarmTrack(sound) ? (Track)sound : TRACK_MORNING_JOY;
  settings.volumePercent  = constrain(server.arg("volume").toInt(), 0, 100);

  int id = server.hasArg("id") ? server.arg("id").toInt() : -1;
  bool isNew = id < 0 || id >= alarms->count();
  if (isNew) {
    if (alarms->add(settings) < 0) {
      server.send(409, "text/plain", "The clock holds 10 alarms. Delete one first.");
      return;
    }
  } else {
    alarms->change(id, settings);
  }

  storage->saveAlarms(*alarms);
  printAlarm(isNew ? "Alarm added" : "Alarm saved", settings);
  sendAlarms();
}

void Web::deleteAlarm() {
  int id = server.arg("id").toInt();
  if (id >= 0 && id < alarms->count()) {
    printAlarm("Alarm deleted", alarms->settings(id));
    alarms->remove(id);
    storage->saveAlarms(*alarms);
  }
  sendAlarms();
}

void Web::sendLog() {
  String json = "[";
  for (int i = 0; i < log->count(); i++) {
    ClimateReading reading = log->get(i);
    char row[100];
    snprintf(row, sizeof(row), "%s{\"hour\":%d,\"minute\":%d,\"temperatureF\":%.1f,\"humidity\":%.1f}",
             i == 0 ? "" : ",", reading.at.hour, reading.at.minute, reading.temperatureF, reading.humidity);
    json += row;
  }
  json += "]";
  server.send(200, "application/json", json);
}

void Web::setTimeFromPhone() {
  long seconds = server.arg("seconds").toInt();
  if (seconds <= 0) {
    server.send(400, "text/plain", "Missing seconds");
    return;
  }
  timeKeeper->setTime(seconds);
  Serial.println("Clock set from phone");
  sendStatus();
}

void Web::startSleepSound() {
  int track = server.arg("track").toInt();
  if (!isSleepTrack(track)) {
    server.send(400, "text/plain", "Not a sleep sound");
    return;
  }
  int volume = constrain(server.arg("volume").toInt(), 0, 100);
  sleepSounds->setVolume(volume);

  // Moving the volume slider sends the same sound again: just change the volume.
  bool alreadyPlaying = sleepSounds->isOn() && sleepSounds->track() == track;
  if (!alreadyPlaying) sleepSounds->start((Track)track);
  sendStatus();
}

void Web::stopSleepSound() {
  Serial.println("Sleep sound stopped from phone");
  sleepSounds->stop();
  sendStatus();
}

void Web::snoozeFromPhone() {
  Serial.println("Snooze tapped on phone");
  alarms->snooze();
  sendStatus();
}

void Web::stopFromPhone() {
  Serial.println("Stop tapped on phone");
  alarms->stop();
  sendStatus();
}

void Web::startTestAlarm() {
  int sound = server.arg("sound").toInt();
  testSound = isAlarmTrack(sound) ? (Track)sound : TRACK_MORNING_JOY;
  testVolume = constrain(server.arg("volume").toInt(), 0, 100);
  testRingsAt = millis() + 10000;
  testWaiting = true;
  Serial.printf("Test alarm: %s at %d%% rings in 10 seconds\n", trackName(testSound), testVolume);
  sendStatus();
}

void Web::ringTestAlarmWhenDue() {
  if (!testWaiting || millis() < testRingsAt) return;
  testWaiting = false;
  Serial.println("Test alarm ringing");
  alarms->ringTest(testSound, testVolume);
}
