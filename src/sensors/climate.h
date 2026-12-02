// Climate: AM2320 temperature and humidity sensor.
#pragma once

class Climate {
public:
  bool begin();           // false if the sensor does not answer
  bool read();            // take a new reading; false if it failed
  float temperatureF();   // last good temperature, Fahrenheit
  float humidity();       // last good relative humidity, percent
};
