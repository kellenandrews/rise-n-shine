// Controls: the things you touch. Potentiometer, button, touch pad.
//
//   Knob     averaged, and only moves when you turn it by 2% or more,
//            so it doesn't twitch between two numbers while it sits still
//   Button   B1, active LOW. Has to stay pressed 30 ms to count (contacts bounce)
//   Pad      touchRead() drops when a finger is on it. Rather than a fixed number
//            like the labs' 25, it learns the pad's untouched reading at start-up
//            and counts a touch as a big drop from that, so a longer wire or a
//            different pad size still works.
//
// buttonPressed() and padTapped() each report a press once, like handWaved().
// Holding the button or pad down counts as one press, not many.

#include <Arduino.h>
#include "controls.h"
#include "pins.h"

// Knob
const unsigned long KNOB_GAP_MS = 20;   // read 50 times a second
const float KNOB_SMOOTHING = 0.2;       // how much each new reading moves the average
const int KNOB_STEP = 2;                // ignore changes smaller than this, in percent
const int KNOB_LOW_READING = 40;        // the ESP32 reads 0 a little before the end of the turn
const int KNOB_HIGH_READING = 4050;     // and 4095 a little before the other end

// Button
const unsigned long DEBOUNCE_MS = 30;

// Touch pad
const unsigned long PAD_GAP_MS = 10;    // touchRead() takes a moment; no need every loop
const int PAD_CALIBRATION_READS = 16;
const float TOUCHED_FRACTION = 0.7;     // touched when the reading drops below 70% of untouched
const float RELEASED_FRACTION = 0.85;   // released when it comes back above 85%
const float BASELINE_DRIFT = 0.01;      // let the untouched value follow slow changes (humidity)


void Controls::begin() {
  pinMode(BUTTON, INPUT_PULLUP);
  analogSetPinAttenuation(POT, ADC_11db);

  smoothedKnob = analogRead(POT);
  knob = constrain(map((long)smoothedKnob, KNOB_LOW_READING, KNOB_HIGH_READING, 0, 100), 0, 100);

  buttonDown = buttonReading = digitalRead(BUTTON) == LOW;   // held at start-up is not a press

  // Learn what the pad reads untouched. Don't touch it while the clock starts.
  long total = 0;
  for (int i = 0; i < PAD_CALIBRATION_READS; i++) {
    total += touchRead(TOUCH_PAD);
    delay(5);
  }
  padBaseline = (float)total / PAD_CALIBRATION_READS;
}

void Controls::update() {
  unsigned long now = millis();
  readKnob(now);
  readButton(now);
  readPad(now);
}

int Controls::knobPercent() {
  return knob;
}

bool Controls::buttonPressed() {
  bool pressed = pressWaiting;
  pressWaiting = false;   // report each press only once
  return pressed;
}

bool Controls::padTapped() {
  bool tapped = tapWaiting;
  tapWaiting = false;
  return tapped;
}


void Controls::readKnob(unsigned long now) {
  if (now - lastKnobAt < KNOB_GAP_MS) return;
  lastKnobAt = now;

  smoothedKnob += (analogRead(POT) - smoothedKnob) * KNOB_SMOOTHING;
  int percent = constrain(map((long)smoothedKnob, KNOB_LOW_READING, KNOB_HIGH_READING, 0, 100), 0, 100);

  // Small changes are noise, except reaching the very ends, which should always show
  bool bigEnough = abs(percent - knob) >= KNOB_STEP;
  bool atEnd = (percent == 0 || percent == 100) && percent != knob;
  if (bigEnough || atEnd) knob = percent;
}

// The raw reading has to stay the same for 30 ms before it counts.
void Controls::readButton(unsigned long now) {
  bool reading = digitalRead(BUTTON) == LOW;
  if (reading != buttonReading) {
    buttonReading = reading;
    buttonChangedAt = now;
  }
  if (buttonReading != buttonDown && now - buttonChangedAt >= DEBOUNCE_MS) {
    buttonDown = buttonReading;
    if (buttonDown) pressWaiting = true;   // count the press when it goes down
  }
}

// Same debounce as the button, but "down" is the touch reading dropping well
// below the untouched value. It has to come back up past a higher line to
// count as let go, so a finger resting lightly doesn't register many taps.
void Controls::readPad(unsigned long now) {
  if (now - lastPadAt < PAD_GAP_MS) return;
  lastPadAt = now;

  int value = touchRead(TOUCH_PAD);
  bool reading = padReading;
  if (value < padBaseline * TOUCHED_FRACTION) reading = true;
  if (value > padBaseline * RELEASED_FRACTION) reading = false;

  if (reading != padReading) {
    padReading = reading;
    padChangedAt = now;
  }
  if (padReading != padDown && now - padChangedAt >= DEBOUNCE_MS) {
    padDown = padReading;
    if (padDown) tapWaiting = true;
  }

  if (!padReading && value > padBaseline * RELEASED_FRACTION) {
    padBaseline += (value - padBaseline) * BASELINE_DRIFT;
  }
}
