// Sleep sounds: white noise, rain or ocean, looping all night.
//
//   B1 button   Off -> each sleep sound in sound.h in turn (white noise ... crickets) -> Off
//   Knob        volume, while a sleep sound is playing
//   Web page    picks a sound and volume, or stops it (through start / setVolume / stop here)
//
// If the alarm takes over the speaker, the sleep sound notices it has been replaced and lets go.
#pragma once

#include "controls.h"
#include "sound.h"

class SleepSounds {
public:
  void begin(Sound& sound);
  void update(Controls& controls);   // call every loop

  void start(Track track);   // plays at the current volume
  void setVolume(int percent);   // 0 to 100; changes a sound that's playing too
  void next();               // what B1 does: off -> each sleep sound in turn -> off
  void stop();               // fades out, then stops
  bool isOn();
  Track track();
  int volumePercent();

  void setAllowed(bool allowed);   // false while an alarm is going, so B1 can't drown it out

  // Settings
  static const unsigned long FADE_OUT_MS = 2000;
  static const int DEFAULT_VOLUME = 30;     // percent, used until the knob is turned
  static const int KNOB_DEADBAND = 3;       // percent; ignore knob jitter smaller than this
  static const int TIMER_MINUTES = 0;       // fade out after this long; 0 = play all night

private:
  Sound* sound = nullptr;
  bool on = false;
  bool stopping = false;
  bool allowed = true;
  Track current = TRACK_WHITE_NOISE;
  int volume = DEFAULT_VOLUME;
  int lastKnob = -1;
  unsigned long startedAt = 0;
  unsigned long stopAt = 0;

  void followKnob(int knob);
};
