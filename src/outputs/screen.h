// Screen: OLED display (128 x 64, I2C 0x3C).
//
//   +--------------------------------+
//   | Alarm 7:30 AM        72°F 45%  |   top line: next alarm, temperature and humidity
//   |                                |
//   |          6:58 AM               |   big clock
//   |                                |
//   | Snoozed until 7:39 AM          |   bottom line: short messages
//   +--------------------------------+
//
// The show... calls only store what to show. update() redraws when something changed.
#pragma once

#include <SSD1306Wire.h>
#include "timekeeper.h"

class Screen {
public:
  void begin();
  void showStartup(const char* step);   // splash screen with what it's starting, e.g. "Joining WiFi"
  void update();                        // call every loop; redraws when needed, clears old messages
  void showClock(ClockTime now, ClockTime nextAlarm, bool alarmEnabled);
  void showNoClock();                   // time not known yet
  void showClimate(float temperatureF, float humidity);
  // e.g. "Snoozed", "No WiFi". With ms = 0 it stays until replaced. With a time, it shows on top
  // for that long, then the lasting message comes back.
  void showMessage(const char* text, unsigned long ms = 0);
  void clearMessage();                  // clears both kinds
  void setDim(bool dim);                // lower contrast for a dark room

private:
  // 100 kHz: the library's default 700 kHz is too fast with the AM2320 on the same wires,
  // and garbled transfers shift the picture (text cut off and wrapped to the other edge).
  SSD1306Wire lcd{0x3c, SDA, SCL, GEOMETRY_128_64, I2C_ONE, 100000};
  bool changed = true;

  bool clockKnown = false;
  ClockTime time = {0, 0};
  ClockTime alarmTime = {0, 0};
  bool alarmOn = false;

  bool hasClimate = false;
  float temperatureF = 0;
  float humidity = 0;

  char lasting[32] = "";                // stays until replaced
  char brief[32] = "";                  // shows on top of it for a while
  unsigned long briefAt = 0;            // millis() when the brief message was shown
  unsigned long briefMs = 0;

  void draw();
};
