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
#include "alarm.h"
#include "presence.h"
#include "sleeplog.h"
#include "storage.h"
#include "timekeeper.h"
#include "web.h"

SSD1306Wire lcd(0x3c, SDA, SCL);
Adafruit_NeoPixel ring(16, NEOPIXEL, NEO_GRB + NEO_KHZ800);

TimeKeeper timeKeeper;
Alarm clockAlarm;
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
  clockAlarm.begin(storage.loadAlarm());
  sleepLog.begin();
  presence.begin();
  web.begin(clockAlarm, sleepLog, storage, timeKeeper);
  timeKeeper.begin();
}

void reportStateChanges(ClockTime now) {
  AlarmState state = clockAlarm.state();
  if (state == lastReportedState) return;
  lastReportedState = state;

  const char* names[] = {"Idle", "Sunrise", "Ringing", "Snoozed"};
  Serial.printf("%02d:%02d  %s\n", now.hour, now.minute, names[(int)state]);
}

void loop() {
  web.update();
  presence.update();

  if (!timeKeeper.isSet()) return;
  ClockTime now = timeKeeper.now();

  clockAlarm.update(now);
  if (presence.handWaved()) clockAlarm.snooze();
  if (presence.isStandingInFront()) clockAlarm.stop();

  reportStateChanges(now);
}
