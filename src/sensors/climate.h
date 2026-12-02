// Climate: AM2320 temperature and humidity sensor.
#pragma once

#include <Adafruit_AM2320.h>

class Climate {
public:
  bool begin();           // false if the sensor does not answer
  bool read();            // take a new reading; false if it failed
  float temperatureF();   // last good temperature, Fahrenheit (NAN until the first good reading)
  float humidity();       // last good relative humidity, percent (NAN until the first good reading)

private:
  Adafruit_AM2320 sensor;
  float lastTemperatureF = NAN;
  float lastHumidity = NAN;
  bool lastReadWorked = false;
  unsigned long lastAttemptAt = 0;
  bool attempted = false;
};
