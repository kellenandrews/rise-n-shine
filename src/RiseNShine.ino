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
#include "presence.h"
#include "sleeplog.h"
#include "sound.h"
#include "storage.h"
#include "timekeeper.h"
#include "web.h"

SSD1306Wire lcd(0x3c, SDA, SCL);
Adafruit_NeoPixel ring(16, NEOPIXEL, NEO_GRB + NEO_KHZ800);

TimeKeeper timeKeeper;
Alarms alarms;
Storage storage;
SleepLog sleepLog;
Presence presence;
Sound sound;
Web web;

AlarmState lastReportedState = AlarmState::Idle;

void setup() {
  Serial.begin(115200);

  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(LED, OUTPUT);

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
  bool playerReady = sound.begin();
  Serial.println(playerReady ? "Sound: DFPlayer and SD card ready" : "Sound: no DFPlayer or SD card, using the buzzer");
  web.begin(alarms, sleepLog, sound, storage, timeKeeper);
  timeKeeper.begin();
}

// A sleep sound plays until a sunrise starts. The alarm sound plays while an alarm rings.
void playTheRightSound() {
  Track playing = sound.playingTrack();

  bool alarmIsGoing = alarms.state() != AlarmState::Idle;
  if (isSleepTrack(playing) && alarmIsGoing) {
    sound.stop();
    playing = TRACK_NONE;
    Serial.println("Sleep sound stopped for the alarm");
  }

  bool ringing = alarms.isRinging();
  if (ringing && !isAlarmTrack(playing)) {
    AlarmSettings ringingAlarm = alarms.activeSettings();
    Track alarmSound = isAlarmTrack(ringingAlarm.sound) ? ringingAlarm.sound : TRACK_MORNING_JOY;
    sound.setVolume(ringingAlarm.volumePercent);
    sound.loop(alarmSound);
  }
  if (!ringing && isAlarmTrack(playing)) {
    sound.stop();
  }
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
  sound.update();
  announceRoomChanges();

  bool waved = presence.handWaved();         // read every loop so nothing old is left waiting
  bool stood = presence.stoodInFront();
  if (waved) Serial.println("Hand wave seen");
  if (stood) Serial.println("Someone stood in front");

  if (!timeKeeper.isSet()) return;
  ClockTime now = timeKeeper.now();
  announceClockSet(now);

  alarms.update(now);
  if (waved) alarms.snooze();
  if (stood) alarms.stop();
  playTheRightSound();

  announceAlarmChanges(now);
}
