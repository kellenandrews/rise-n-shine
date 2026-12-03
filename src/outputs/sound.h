// Sound: DFPlayer Mini and speaker.
//
// SD card layout (FAT32): a folder named "mp3" with files named by track number.
//   /mp3/0001.mp3   alarm
//   /mp3/0002.mp3   white noise
//   /mp3/0003.mp3   rain
//   /mp3/0004.mp3   ocean
// The DFPlayer finds files in the mp3 folder by name, so the order you copy them in doesn't matter.
//
// Anyone can use it: the sleep sounds (sleepsounds.h) and the alarm both call loop() and fadeTo().
// Only one track plays at a time, so whoever calls loop() last takes over the speaker.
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
  void update();                 // call every loop; restarts looping tracks, steps fades
  void play(Track track);        // play once
  void loop(Track track);        // repeat until stop()
  void stop();
  void setVolume(int percent);   // 0 to 100, right away
  void fadeTo(int percent, unsigned long ms);   // slide the volume there over ms milliseconds
  int volume();                  // current volume, 0 to 100
  bool isPlaying();
  Track track();                 // what is playing (meaningless when isPlaying() is false)
  bool hasPlayer();              // true when the DFPlayer and SD card answered at startup

private:
  bool ready = false;            // DFPlayer answered and has files
  bool playing = false;
  bool looping = false;
  Track current = TRACK_ALARM;
  unsigned long startedAt = 0;   // millis() when the current track started

  int volumeNow = 50;            // percent
  int fadeFrom = 50;
  int fadeTarget = 50;
  unsigned long fadeStart = 0;
  unsigned long fadeMs = 0;
  int sentLevel = -1;            // last 0 to 30 level sent to the DFPlayer

  void startTrack(Track track);
  void sendVolume();
};
