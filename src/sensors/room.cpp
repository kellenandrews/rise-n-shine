// Room: photoresistor. How bright the room is.
//
// Wiring: 3.3V -> LDR -> pin 32 -> 10k resistor -> GND.
// More light means less resistance in the LDR, so a higher voltage on the pin.
//
// The ESP32's analog reads jump around by a few percent, so each reading is
// an average of several. isDark() switches at two different levels, so a room
// right at the edge does not make the screen flicker between dim and bright.
// Run test 6 in the parts test to see the numbers in your room and tune these.

#include <Arduino.h>
#include "room.h"
#include "pins.h"

const int SAMPLES = 8;              // readings averaged together
const int FULL_SCALE = 4095;        // 12-bit analog read
const int DARK_BELOW_PERCENT = 10;  // goes dark when the room drops under this
const int LIGHT_ABOVE_PERCENT = 15; // and only counts as light again above this


void Room::begin() {
  analogSetPinAttenuation(LDR, ADC_11db);   // read the full 0 to 3.3 V
  dark = lightPercent() < DARK_BELOW_PERCENT;
}

int Room::lightPercent() {
  long total = 0;
  for (int i = 0; i < SAMPLES; i++) {
    total += analogRead(LDR);
  }
  int average = total / SAMPLES;
  return average * 100 / FULL_SCALE;
}

bool Room::isDark() {
  int percent = lightPercent();
  if (dark && percent > LIGHT_ABOVE_PERCENT) dark = false;
  if (!dark && percent < DARK_BELOW_PERCENT) dark = true;
  return dark;
}
