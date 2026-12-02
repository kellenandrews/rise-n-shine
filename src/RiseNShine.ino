/* CICS256: Make
 * Final project: Rise N Shine
 */

#include <Arduino.h>
#include <Wire.h>
#include <SSD1306Wire.h>
#include <Adafruit_NeoPixel.h>
#include "pins.h"
#include "pitches.h"
#include "font.h"
#include "alarms.h"
#include "climate.h"
#include "presence.h"
#include "sleeplog.h"
#include "storage.h"
#include "timekeeper.h"
#include "web.h"

SSD1306Wire lcd(0x3c, SDA, SCL);
Adafruit_NeoPixel ring(16, NEOPIXEL, NEO_GRB + NEO_KHZ800);

TimeKeeper timeKeeper;
Alarms alarms;
Climate climate;
Storage storage;
SleepLog sleepLog;
Presence presence;
Web web;

AlarmState lastReportedState = AlarmState::Idle;

void setup() {
  Serial.begin(115200);

  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  ledcSetup(0, 5000, 8);
  ledcAttachPin(BUZZER, 0);

  ring.begin();
  ring.setBrightness(32);
  ring.clear();
  ring.show();

  lcd.init();
  lcd.flipScreenVertically();
  lcd.setFont(ArialMT_Plain_24);
  lcd.clear();
  lcd.drawString(0, 0, "Rise N Shine");
  lcd.display();

  storage.begin();
  storage.loadAlarms(alarms);
  sleepLog.begin();
  for (int i = 0; i < alarms.count(); i++) printAlarm("Alarm loaded", alarms.settings(i));
  presence.begin();
  if (!climate.begin()) Serial.println("AM2320 did not answer: check SDA 21 / SCL 22");
  web.begin(alarms, sleepLog, storage, timeKeeper);
  timeKeeper.begin();
}

void announceRoomChanges() {
  static float announcedCm = -100;
  if (!presence.knowsRoom() || fabs(presence.roomCm() - announcedCm) < 5) return;
  announcedCm = presence.roomCm();
  Serial.printf("Room learned: usually %.0f cm in front\n", announcedCm);
}

void announceClockSet(ClockTime now) {
  static bool announced = false;
  if (announced) return;
  announced = true;

  char time[9];
  formatTime(now, time, sizeof(time));
  Serial.printf("Clock set: it's %s\n", time);
}

// Every 10 minutes, add a temperature/humidity reading to the overnight log.
// If the sensor misses, try again on the next loop (Climate waits 2 s between tries).
const unsigned long CLIMATE_LOG_GAP_MS = 10UL * 60 * 1000;

void logClimate(ClockTime now) {
  static unsigned long loggedAt = 0;
  static bool loggedOnce = false;
  if (loggedOnce && millis() - loggedAt < CLIMATE_LOG_GAP_MS) return;
  if (!climate.read()) return;

  loggedAt = millis();
  loggedOnce = true;
  sleepLog.record({now, climate.temperatureF(), climate.humidity()});

  char time[9];
  formatTime(now, time, sizeof(time));
  Serial.printf("%s  Logged %.1f F, %.0f%% humidity\n", time, climate.temperatureF(), climate.humidity());
}

void announceAlarmChanges(ClockTime now) {
  AlarmState state = alarms.state();
  if (state == lastReportedState) return;
  AlarmState previous = lastReportedState;
  lastReportedState = state;

  AlarmSettings settings = alarms.activeSettings();
  char time[9], alarmTime[9], snoozeEnds[9];
  formatTime(now, time, sizeof(time));
  formatTime(settings.time, alarmTime, sizeof(alarmTime));
  formatTime(addMinutes(now, settings.snoozeMinutes), snoozeEnds, sizeof(snoozeEnds));

  switch (state) {
    case AlarmState::Sunrise:
      Serial.printf("%s  Sunrise started, the alarm rings at %s\n", time, alarmTime);
      break;
    case AlarmState::Ringing:
      if (previous == AlarmState::Snoozed) Serial.printf("%s  Snooze over, ringing again\n", time);
      else Serial.printf("%s  Alarm ringing\n", time);
      break;
    case AlarmState::Snoozed:
      Serial.printf("%s  Snoozed until %s\n", time, snoozeEnds);
      break;
    case AlarmState::Idle:
      if (previous == AlarmState::Sunrise) Serial.printf("%s  Sunrise cancelled, no alarm today\n", time);
      else Serial.printf("%s  Alarm stopped\n", time);
      break;
  }
}

void loop() {
  web.update();
  presence.setLearning(alarms.state() == AlarmState::Idle);
  presence.update();
  announceRoomChanges();

  if (!timeKeeper.isSet()) return;
  ClockTime now = timeKeeper.now();
  announceClockSet(now);
  logClimate(now);

  alarms.update(now);
  if (presence.handWaved()) {
    Serial.println("Hand wave seen");
    alarms.snooze();
  }
  if (presence.isStandingInFront()) alarms.stop();

  announceAlarmChanges(now);
}
