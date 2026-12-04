// Controls: the things you touch. Potentiometer, button, touch pad.
#pragma once

class Controls {
public:
  void begin();
  void update();          // call every loop; reads and debounces the inputs
  int knobPercent();      // potentiometer position, 0 to 100
  bool buttonPressed();   // true once per press of B1
  bool padTapped();       // true once per tap of the touch pad

private:
  // Knob
  float smoothedKnob = 0;
  int knob = 0;
  unsigned long lastKnobAt = 0;

  // Button
  bool buttonDown = false;          // the debounced state
  bool buttonReading = false;       // the raw state, which may still be bouncing
  unsigned long buttonChangedAt = 0;
  bool pressWaiting = false;        // a press happened and nobody has asked yet

  // Touch pad
  float padBaseline = 0;            // the pad's reading when nobody touches it
  bool padDown = false;
  bool padReading = false;
  unsigned long padChangedAt = 0;
  unsigned long lastPadAt = 0;
  bool tapWaiting = false;

  void readKnob(unsigned long now);
  void readButton(unsigned long now);
  void readPad(unsigned long now);
};
