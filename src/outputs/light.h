// Light: NeoPixel ring. Sunrise fade and night light.
#pragma once

#include <Adafruit_NeoPixel.h>
#include "pins.h"

class Light {
public:
  void begin();
  void showSunrise(float progress);    // 0.0 = dark, 1.0 = full morning light
  void showNightLight();               // dim warm glow
  void setMaxBrightness(int percent);  // ceiling for everything above, 0 to 100
  void off();

  // 16 LEDs at full white pull about 1 A. Over USB, keep the ceiling at 50% or below.
  static const int DEFAULT_MAX_BRIGHTNESS = 50;

private:
  Adafruit_NeoPixel ring{16, NEOPIXEL, NEO_GRB + NEO_KHZ800};   // 16 LEDs
  int maxPercent = DEFAULT_MAX_BRIGHTNESS;
  uint32_t shown = 0xFFFFFFFF;          // color on the ring now; only send when it changes

  void fill(uint8_t r, uint8_t g, uint8_t b, bool gamma);
};
