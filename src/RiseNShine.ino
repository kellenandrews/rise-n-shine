/* CICS256: Make
 * Final project: Rise N Shine
 */

#include <Arduino.h>
#include <Wire.h>
#include <esp_system.h>
#include "pins.h"
#include "pitches.h"
#include "font.h"
#include "alarms.h"
#include "climate.h"
#include "controls.h"
#include "light.h"
#include "presence.h"
#include "screen.h"
#include "sleeplog.h"
#include "sleepsounds.h"
#include "sound.h"
#include "storage.h"
#include "timekeeper.h"
#include "web.h"

TimeKeeper timeKeeper;
Alarms alarms;
Climate climate;
Storage storage;
SleepLog sleepLog;
Presence presence;
Web web;

// Outputs
Light light;
Sound sound;
SleepSounds sleepSounds;
Screen screen;
Controls controls;

AlarmState lastReportedState = AlarmState::Idle;
bool nightLightOn = false;  // the ring stays dark until a sunrise; tap the touch pad for a night light

void updateScreen(bool clockSet, ClockTime now);

// Why the board last restarted. "brownout" means the power dipped, e.g. the speaker or LEDs pulled too much.
const char* resetReason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:  return "power on";
    case ESP_RST_EXT:      return "reset button";
    case ESP_RST_SW:       return "restarted by code";
    case ESP_RST_PANIC:    return "CRASH (see the error above)";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "WATCHDOG (something got stuck)";
    case ESP_RST_BROWNOUT: return "BROWNOUT (power dipped too low)";
    default:               return "other";
  }
}

// Shows each startup step on the screen and in the Serial Monitor, so a hang shows where it stopped.
void startupStep(const char* step) {
  Serial.printf("Startup: %s...\n", step);
  screen.showStartup(step);
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\n\nRise N Shine starting. Last restart: %s\n", resetReason());

  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(LED, OUTPUT);

  screen.begin();             // shows "Rise N Shine" while the rest starts up
  startupStep("Light");
  light.begin();
  startupStep("Controls");
  controls.begin();
  startupStep("Sound");
  bool playerReady = sound.begin();   // takes about 2 seconds while the DFPlayer resets; also sets up the buzzer
  Serial.println(playerReady ? "Sound: DFPlayer and SD card ready" : "Sound: no DFPlayer or SD card, using the buzzer");
  sleepSounds.begin(sound);

  startupStep("Saved alarms");
  storage.begin();
  storage.loadAlarms(alarms);
  sleepLog.begin();
  for (int i = 0; i < alarms.count(); i++) printAlarm("Alarm loaded", alarms.settings(i));
  startupStep("Distance sensor");
  presence.begin();
  startupStep("Temperature sensor");
  if (!climate.begin()) Serial.println("AM2320 did not answer: check SDA 21 / SCL 22");
  startupStep("WiFi");
  web.begin(alarms, sleepLog, sound, sleepSounds, storage, timeKeeper);
  timeKeeper.begin();

  Serial.println("Startup: done");
  if (!web.isConnected()) screen.showMessage("WiFi: Rise N Shine", 10000);
  updateScreen(false, ClockTime{0, 0});   // swap the splash for the clock screen right away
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
  char time[9], alarmTime[9], snoozeEnds[9], message[32];
  formatTime(now, time, sizeof(time));
  formatTime(settings.time, alarmTime, sizeof(alarmTime));
  formatTime(addMinutes(now, settings.snoozeMinutes), snoozeEnds, sizeof(snoozeEnds));

  switch (state) {
    case AlarmState::Sunrise:
      Serial.printf("%s  Sunrise started, the alarm rings at %s\n", time, alarmTime);
      screen.showMessage("Good morning soon");
      break;
    case AlarmState::Ringing:
      if (previous == AlarmState::Snoozed) Serial.printf("%s  Snooze over, ringing again\n", time);
      else Serial.printf("%s  Alarm ringing\n", time);
      screen.showMessage("Wave: snooze  Stand: off");
      break;
    case AlarmState::Snoozed:
      Serial.printf("%s  Snoozed until %s\n", time, snoozeEnds);
      snprintf(message, sizeof(message), "Snoozed until %s", snoozeEnds);
      screen.showMessage(message);
      break;
    case AlarmState::Idle:
      if (previous == AlarmState::Sunrise) Serial.printf("%s  Sunrise cancelled, no alarm today\n", time);
      else Serial.printf("%s  Alarm stopped\n", time);
      screen.clearMessage();
      screen.showMessage(previous == AlarmState::Sunrise ? "Sunrise cancelled" : "Alarm off", 5000);
      break;
  }
}

// The soonest enabled alarm, for the top line of the screen. False when none are on.
bool findNextAlarm(ClockTime now, ClockTime& next) {
  int soonest = -1;
  for (int i = 0; i < alarms.count(); i++) {
    AlarmSettings settings = alarms.settings(i);
    if (!settings.enabled) continue;
    int minutes = minutesBetween(now, settings.time);
    if (soonest == -1 || minutes < soonest) {
      soonest = minutes;
      next = settings.time;
    }
  }
  return soonest != -1;
}

// ---------- Outputs ----------

// Touch pad: night light on/off.
void handleNightLightPad() {
  if (!controls.padTapped()) return;
  nightLightOn = !nightLightOn;
  Serial.println(nightLightOn ? "Night light on" : "Night light off");
  screen.showMessage(nightLightOn ? "Night light on" : "Night light off", 2000);
}

// B1 and the knob: sleep sounds. Tell the screen when the sound or volume changes.
void updateSleepSounds() {
  sleepSounds.setAllowed(alarms.state() == AlarmState::Idle);   // matches playTheRightSound()
  bool wasOn = sleepSounds.isOn();
  Track wasTrack = sleepSounds.track();
  int wasVolume = sleepSounds.volumePercent();

  sleepSounds.update(controls);

  if (sleepSounds.isOn() != wasOn || sleepSounds.track() != wasTrack || sleepSounds.volumePercent() != wasVolume) {
    char message[32];
    if (!sleepSounds.isOn() && alarms.state() != AlarmState::Idle) {
      return;   // the alarm took over the speaker; keep the alarm's message on screen
    } else if (!sleepSounds.isOn()) {
      snprintf(message, sizeof(message), "Sleep sound off");
    } else {
      const char* name = trackName(sleepSounds.track());
      snprintf(message, sizeof(message), "%s  %d%%", name, sleepSounds.volumePercent());
    }
    screen.showMessage(message, 3000);
  }
}

// A fresh temperature/humidity reading every 10 seconds for the screen.
// (logClimate() above saves one to the overnight log every 10 minutes.)
void updateClimate() {
  static unsigned long lastReadAt = 0;
  if (lastReadAt != 0 && millis() - lastReadAt < 10000) return;
  lastReadAt = millis();
  climate.read();
}

// The ring: sunrise while an alarm is going, otherwise the night light or nothing.
void updateLight() {
  AlarmState state = alarms.state();
  if (state != AlarmState::Idle) {
    nightLightOn = false;   // the sunrise takes over; the night light stays off afterwards
    light.showSunrise(alarms.sunriseProgress());
  } else if (nightLightOn) {
    light.showNightLight();
  } else {
    light.off();
  }
}

void updateScreen(bool clockSet, ClockTime now) {
  if (clockSet) {
    ClockTime next = {0, 0};
    bool anyAlarm = findNextAlarm(now, next);
    screen.showClock(now, next, anyAlarm);
  } else {
    screen.showNoClock();
  }

  if (!isnan(climate.temperatureF())) screen.showClimate(climate.temperatureF(), climate.humidity());
  screen.update();
}

void loop() {
  web.update();
  controls.update();
  sound.update();
  presence.setLearning(alarms.state() == AlarmState::Idle);
  presence.update();
  announceRoomChanges();

  bool waved = presence.handWaved();         // read every loop so nothing old is left waiting
  bool stood = presence.stoodInFront();
  if (waved) Serial.println("Hand wave seen");
  if (stood) Serial.println("Someone stood in front");

  handleNightLightPad();
  updateSleepSounds();

  bool clockSet = timeKeeper.isSet();
  ClockTime now = clockSet ? timeKeeper.now() : ClockTime{0, 0};
  if (clockSet) {
    announceClockSet(now);
    logClimate(now);

    alarms.update(now);
    if (waved) alarms.snooze();
    if (stood) alarms.stop();
    playTheRightSound();

    announceAlarmChanges(now);
  }

  updateClimate();
  updateLight();
  updateScreen(clockSet, now);
}
