// Sound: DFPlayer Mini and speaker.
#pragma once

// Track numbers match the files in the SD card's mp3 folder (0001.mp3, ...).
enum Track {
  TRACK_ALARM = 1,
  TRACK_WHITE_NOISE = 2,
  TRACK_RAIN = 3,
  TRACK_OCEAN = 4,
};

class Sound {
public:
  bool begin();                  // false if the player or SD card is missing
  void play(Track track);        // play once
  void loop(Track track);        // repeat until stop()
  void stop();
  void setVolume(int percent);   // 0 to 100
  bool isPlaying();
};
