#include <Arduino.h>
#include "pins.h"
#include "light.h"

// The sunrise, as colors along the way. Progress 0 is a dim red glow, 1 is warm white.
// It starts at a glow you can see, not black: after gamma correction anything darker
// rounds to off, and the ring would stay dark for the first several minutes.
struct SunriseStep {
  float at;
  uint8_t r, g, b;
};

static const SunriseStep SUNRISE[] = {
  {0.00f, 160,   8,   0},   // first glow, deep red (about 10 of 255 after the 50% ceiling and gamma)
  {0.40f, 255,  50,   0},   // orange
  {0.70f, 255, 130,  30},   // golden
  {1.00f, 255, 210, 160},   // warm white
};
static const int SUNRISE_STEPS = sizeof(SUNRISE) / sizeof(SUNRISE[0]);

static const uint8_t NIGHT_R = 40, NIGHT_G = 10, NIGHT_B = 0;   // dim amber

static uint8_t blend(uint8_t from, uint8_t to, float t) {
  return from + (to - from) * t;
}

void Light::begin() {
  ring.begin();
  ring.setBrightness(255);   // brightness is handled here with maxPercent instead
  off();
}

void Light::showSunrise(float progress) {
  progress = constrain(progress, 0.0f, 1.0f);
  int i = 1;
  while (i < SUNRISE_STEPS - 1 && progress > SUNRISE[i].at) i++;
  const SunriseStep& a = SUNRISE[i - 1];
  const SunriseStep& b = SUNRISE[i];
  float t = (progress - a.at) / (b.at - a.at);
  fill(blend(a.r, b.r, t), blend(a.g, b.g, t), blend(a.b, b.b, t), true);
}

void Light::showNightLight() {
  fill(NIGHT_R, NIGHT_G, NIGHT_B, false);   // no gamma: it would round a glow this dim down to nothing
}

void Light::setMaxBrightness(int percent) {
  maxPercent = constrain(percent, 0, 100);
  shown = 0xFFFFFFFF;   // redraw at the new ceiling next time
}

void Light::off() {
  fill(0, 0, 0, false);
}

// Same color on every LED, scaled to the ceiling. Gamma correction makes the sunrise fade look even to the eye.
void Light::fill(uint8_t r, uint8_t g, uint8_t b, bool gamma) {
  r = r * maxPercent / 100;
  g = g * maxPercent / 100;
  b = b * maxPercent / 100;
  if (gamma) { r = ring.gamma8(r); g = ring.gamma8(g); b = ring.gamma8(b); }
  uint32_t color = ring.Color(r, g, b);
  if (color == shown) return;
  ring.fill(color);
  ring.show();
  shown = color;
}
