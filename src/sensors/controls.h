// Controls: the things you touch. Potentiometer, button, touch pad.
#pragma once

class Controls {
public:
  void begin();
  void update();          // call every loop; reads and debounces the inputs
  int knobPercent();      // potentiometer position, 0 to 100
  bool buttonPressed();   // true once per press of B1
  bool padTapped();       // true once per tap of the touch pad
};
