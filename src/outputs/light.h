// Light: NeoPixel ring. Sunrise fade and night light.
#pragma once

class Light {
public:
  void begin();
  void showSunrise(float progress);    // 0.0 = dark, 1.0 = full morning light
  void showNightLight();               // dim warm glow
  void setMaxBrightness(int percent);  // ceiling for everything above, 0 to 100
  void off();
};
