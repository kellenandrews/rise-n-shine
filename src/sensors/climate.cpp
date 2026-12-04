// Climate: AM2320 temperature and humidity sensor.
//
// The AM2320 needs 2 seconds between readings, or it hands back the old
// numbers (or nothing). So read() only talks to the sensor every 2 seconds;
// asking sooner just says whether the reading from a moment ago worked.
// A failed or nonsense reading never replaces the last good one.

#include <Arduino.h>
#include "climate.h"

const unsigned long READ_GAP_MS = 2000;   // the sensor's minimum time between readings
const int BEGIN_TRIES = 3;                // it sleeps between readings and can miss the first poke
const unsigned long BEGIN_RETRY_MS = 100;

// Anything outside these is a bad reading, not a real bedroom
const float LOWEST_F = -4;     // -20 C
const float HIGHEST_F = 140;   //  60 C


bool Climate::begin() {
  sensor.begin();   // starts I2C on SDA 21 / SCL 22; does not check the sensor is there
  for (int i = 0; i < BEGIN_TRIES; i++) {
    attempted = false;   // let read() go straight to the sensor
    if (read()) return true;
    delay(BEGIN_RETRY_MS);
  }
  return false;
}

bool Climate::read() {
  unsigned long now = millis();
  if (attempted && now - lastAttemptAt < READ_GAP_MS) return lastReadWorked;
  attempted = true;
  lastAttemptAt = now;

  float celsius = sensor.readTemperature();
  float percent = sensor.readHumidity();
  float fahrenheit = celsius * 9 / 5 + 32;

  bool sensible = !isnan(celsius) && !isnan(percent)
               && fahrenheit >= LOWEST_F && fahrenheit <= HIGHEST_F
               && percent >= 0 && percent <= 100;
  lastReadWorked = sensible;
  if (!sensible) return false;

  lastTemperatureF = fahrenheit;
  lastHumidity = percent;
  return true;
}

float Climate::temperatureF() {
  return lastTemperatureF;
}

float Climate::humidity() {
  return lastHumidity;
}
