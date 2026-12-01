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


bool Web::begin(Alarm& alarm, SleepLog& log, Storage& storage, TimeKeeper& timeKeeper) {
  this->alarm = &alarm;
  this->log = &log;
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
    return false;
  }
  Serial.printf("Page: http://%s.local  or  http://%s\n", ADDRESS_NAME, WiFi.localIP().toString().c_str());
  return true;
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
  server.on("/api/alarm", HTTP_GET, [this]() { sendAlarm(); });
  server.on("/api/alarm", HTTP_POST, [this]() { saveAlarm(); });
  server.on("/api/log", HTTP_GET, [this]() { sendLog(); });
  server.on("/api/time", HTTP_POST, [this]() { setTimeFromPhone(); });
  server.onNotFound([this]() { server.send(404, "text/plain", "Not found"); });
}


void Web::sendStatus() {
  ClockTime now = timeKeeper->now();
  bool hasClimate = log->count() > 0;
  ClimateReading newest = hasClimate ? log->get(log->count() - 1) : ClimateReading{};
  char json[200];
  snprintf(json, sizeof(json),
           "{\"timeSet\":%s,\"hour\":%d,\"minute\":%d,\"state\":\"%s\","
           "\"hasClimate\":%s,\"temperatureF\":%.1f,\"humidity\":%.1f}",
           timeKeeper->isSet() ? "true" : "false", now.hour, now.minute,
           stateName(alarm->state()),
           hasClimate ? "true" : "false",
           newest.temperatureF, newest.humidity);
  server.send(200, "application/json", json);
}

void Web::sendAlarm() {
  AlarmSettings settings = alarm->settings();
  char json[200];
  snprintf(json, sizeof(json),
           "{\"hour\":%d,\"minute\":%d,\"enabled\":%s,\"sunriseMinutes\":%d,"
           "\"snoozeMinutes\":%d,\"sound\":%d,\"volume\":%d}",
           settings.time.hour, settings.time.minute, settings.enabled ? "true" : "false",
           settings.sunriseMinutes, settings.snoozeMinutes, settings.sound, settings.volumePercent);
  server.send(200, "application/json", json);
}

void Web::saveAlarm() {
  AlarmSettings settings = alarm->settings();
  settings.time.hour      = constrain(server.arg("hour").toInt(), 0, 23);
  settings.time.minute    = constrain(server.arg("minute").toInt(), 0, 59);
  settings.enabled        = server.arg("enabled") == "1";
  settings.sunriseMinutes = constrain(server.arg("sunriseMinutes").toInt(), 0, 60);
  settings.snoozeMinutes  = constrain(server.arg("snoozeMinutes").toInt(), 1, 30);
  settings.sound          = (Track)constrain(server.arg("sound").toInt(), TRACK_ALARM, TRACK_OCEAN);
  settings.volumePercent  = constrain(server.arg("volume").toInt(), 0, 100);

  alarm->setSettings(settings);
  storage->saveAlarm(settings);
  sendAlarm();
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
  sendStatus();
}
