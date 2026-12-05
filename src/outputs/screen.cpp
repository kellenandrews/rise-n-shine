#include <Arduino.h>
#include "screen.h"

void Screen::begin() {
  lcd.init();
  lcd.flipScreenVertically();
  showStartup("Starting");
}

void Screen::showStartup(const char* step) {
  lcd.clear();
  lcd.setFont(ArialMT_Plain_16);
  lcd.setTextAlignment(TEXT_ALIGN_CENTER);
  lcd.drawString(64, 14, "Rise N Shine");
  lcd.setFont(ArialMT_Plain_10);
  lcd.drawString(64, 44, step);
  lcd.display();
  changed = true;   // the clock screen gets drawn fresh once startup is done
}

void Screen::update() {
  if (brief[0] != '\0' && millis() - briefAt >= briefMs) {
    brief[0] = '\0';
    changed = true;
  }
  if (!changed) return;
  changed = false;
  draw();
}

void Screen::showClock(ClockTime now, ClockTime nextAlarm, bool alarmEnabled) {
  if (clockKnown && now.hour == time.hour && now.minute == time.minute &&
      alarmEnabled == alarmOn && (!alarmEnabled || minutesBetween(nextAlarm, alarmTime) == 0)) return;
  clockKnown = true;
  time = now;
  alarmTime = nextAlarm;
  alarmOn = alarmEnabled;
  changed = true;
}

void Screen::showNoClock() {
  if (!clockKnown) return;
  clockKnown = false;
  changed = true;
}

void Screen::showClimate(float temperatureF, float humidity) {
  // Only redraw for changes you'd see on screen (whole degrees, whole percent).
  if (hasClimate && (int)round(temperatureF) == (int)round(this->temperatureF) &&
      (int)round(humidity) == (int)round(this->humidity)) return;
  hasClimate = true;
  this->temperatureF = temperatureF;
  this->humidity = humidity;
  changed = true;
}

void Screen::showMessage(const char* text, unsigned long ms) {
  char* slot = ms == 0 ? lasting : brief;
  if (ms != 0) { briefAt = millis(); briefMs = ms; }
  if (strcmp(text, slot) == 0) return;
  strncpy(slot, text, sizeof(lasting) - 1);
  slot[sizeof(lasting) - 1] = '\0';
  changed = true;
}

void Screen::clearMessage() {
  if (lasting[0] == '\0' && brief[0] == '\0') return;
  lasting[0] = brief[0] = '\0';
  changed = true;
}

void Screen::setDim(bool dim) {
  lcd.setContrast(dim ? 10 : 255);
}

void Screen::draw() {
  lcd.clear();
  char text[24];

  // Top line: next alarm on the left, climate on the right.
  lcd.setFont(ArialMT_Plain_10);
  lcd.setTextAlignment(TEXT_ALIGN_LEFT);
  if (alarmOn) {
    char at[9];
    formatTime(alarmTime, at, sizeof(at));
    snprintf(text, sizeof(text), "Alarm %s", at);
    lcd.drawString(0, 0, text);
  } else {
    lcd.drawString(0, 0, "No alarm");
  }
  if (hasClimate) {
    lcd.setTextAlignment(TEXT_ALIGN_RIGHT);
    snprintf(text, sizeof(text), "%d\xC2\xB0" "F %d%%", (int)round(temperatureF), (int)round(humidity));
    lcd.drawString(128, 0, text);
  }

  // Big clock in the middle.
  lcd.setFont(ArialMT_Plain_24);
  lcd.setTextAlignment(TEXT_ALIGN_CENTER);
  if (clockKnown) {
    formatTime(time, text, sizeof(text));
    lcd.drawString(64, 18, text);
  } else {
    lcd.drawString(64, 18, "--:--");
  }

  // Bottom line: the message.
  const char* message = brief[0] != '\0' ? brief : lasting;
  if (message[0] != '\0') {
    lcd.setFont(ArialMT_Plain_10);
    lcd.drawString(64, 51, message);   // 10 pt text is 13 px tall, so this ends on the last row
  }

  lcd.display();
}
