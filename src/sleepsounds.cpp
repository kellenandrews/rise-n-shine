#include <Arduino.h>
#include "sleepsounds.h"

static const char* trackName(Track track) {
  switch (track) {
    case TRACK_WHITE_NOISE: return "White noise";
    case TRACK_RAIN:        return "Rain";
    case TRACK_OCEAN:       return "Ocean";
    default:                return "Alarm";
  }
}

void SleepSounds::begin(Sound& sound) {
  this->sound = &sound;
}

void SleepSounds::update(Controls& controls) {
  if (!sound) return;

  if (controls.buttonPressed()) {
    if (allowed) next();
    else Serial.println("Sleep sound: not while the alarm is ringing");
  }

  if (!on) return;

  // Someone else (the alarm) took over the speaker: we're done.
  if (!stopping && (!sound->isPlaying() || sound->track() != current)) {
    on = false;
    Serial.println("Sleep sound: replaced by another sound");
    return;
  }

  // Finished fading out: now actually stop.
  if (stopping && millis() >= stopAt) {
    sound->stop();
    on = false;
    stopping = false;
    return;
  }

  // Sleep timer.
  if (!stopping && TIMER_MINUTES > 0 && millis() - startedAt >= (unsigned long)TIMER_MINUTES * 60000UL) {
    Serial.println("Sleep sound: timer up");
    stop();
    return;
  }

  if (!stopping) followKnob(controls.knobPercent());
}

void SleepSounds::start(Track track) {
  if (!sound || !allowed) return;
  if (!sound->hasPlayer()) {
    Serial.println("Sleep sound: no DFPlayer or SD card");
    return;
  }
  current = track;
  on = true;
  stopping = false;
  startedAt = millis();
  sound->setVolume(0);
  sound->loop(track);
  sound->fadeTo(volume, FADE_IN_MS);
  Serial.printf("Sleep sound: %s at %d%%\n", trackName(track), volume);
}

void SleepSounds::next() {
  if (!on || stopping) { start(TRACK_WHITE_NOISE); return; }
  switch (current) {
    case TRACK_WHITE_NOISE: start(TRACK_RAIN); break;
    case TRACK_RAIN:        start(TRACK_OCEAN); break;
    default:                stop(); break;
  }
}

void SleepSounds::stop() {
  if (!on || stopping || !sound) return;
  stopping = true;
  stopAt = millis() + FADE_OUT_MS;
  sound->fadeTo(0, FADE_OUT_MS);
  Serial.println("Sleep sound: off");
}

bool SleepSounds::isOn() {
  return on && !stopping;
}

Track SleepSounds::track() {
  return current;
}

int SleepSounds::volumePercent() {
  return volume;
}

void SleepSounds::setAllowed(bool allowed) {
  this->allowed = allowed;
}

// Only follow the knob when it actually moves, so it doesn't fight the fade-in
// or a volume set some other way.
void SleepSounds::followKnob(int knob) {
  if (lastKnob < 0) { lastKnob = knob; return; }   // first reading: just remember where it is
  if (abs(knob - lastKnob) < KNOB_DEADBAND) return;
  lastKnob = knob;
  volume = knob;
  sound->fadeTo(volume, 200);   // quick slide instead of a jump
  Serial.printf("Sleep sound: volume %d%%\n", volume);
}
