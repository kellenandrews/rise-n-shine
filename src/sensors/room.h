// Room: photoresistor. How bright the room is.
#pragma once

class Room {
public:
  void begin();
  int lightPercent();   // 0 = pitch dark, 100 = bright
  bool isDark();        // true when the room is dark enough to dim the clock

private:
  bool dark = false;
};
