#include <Arduino.h>
#include <DFRobotDFPlayerMini.h>
#include "pins.h"
#include "sound.h"

static HardwareSerial& dfSerial = Serial2;   // the ESP32's built-in third UART, moved to DFPLAYER_RX / DFPLAYER_TX
static DFRobotDFPlayerMini player;

const int MAX_LEVEL = 30;                     // the DFPlayer's volume goes 0 to 30
const unsigned long IGNORE_FINISH_MS = 1000;  // the DFPlayer sometimes reports "finished" twice; ignore repeats

bool Sound::begin() {
  dfSerial.begin(9600, SERIAL_8N1, DFPLAYER_RX, DFPLAYER_TX);
  ready = player.begin(dfSerial);   // takes up to ~2 s while the DFPlayer resets
  if (!ready) {
    Serial.println("Sound: no DFPlayer or no SD card (check wiring, or run the parts test)");
    return false;
  }
  player.setTimeOut(500);
  player.EQ(DFPLAYER_EQ_NORMAL);
  player.outputDevice(DFPLAYER_DEVICE_SD);
  sendVolume();
  Serial.printf("Sound: DFPlayer ready, %d file(s) on the SD card\n", player.readFileCounts());
  return true;
}

void Sound::update() {
  // Volume fade: work out where we should be now, and tell the DFPlayer only when the level changes.
  if (fadeMs > 0) {
    unsigned long elapsed = millis() - fadeStart;
    if (elapsed >= fadeMs) {
      volumeNow = fadeTarget;
      fadeMs = 0;
    } else {
      volumeNow = fadeFrom + (long)(fadeTarget - fadeFrom) * (long)elapsed / (long)fadeMs;
    }
    sendVolume();
  }

  if (!ready) return;

  // Messages from the DFPlayer: track finished, or an error.
  if (player.available()) {
    uint8_t type = player.readType();
    int value = player.read();
    if (type == DFPlayerPlayFinished && playing && millis() - startedAt > IGNORE_FINISH_MS) {
      if (looping) startTrack(current);   // start it again from the top
      else playing = false;
    } else if (type == DFPlayerError) {
      Serial.printf("Sound: DFPlayer error %d\n", value);
    } else if (type == DFPlayerCardRemoved) {
      Serial.println("Sound: SD card removed");
      playing = false;
    }
  }
}

void Sound::play(Track track) {
  looping = false;
  startTrack(track);
}

void Sound::loop(Track track) {
  looping = true;
  startTrack(track);
}

void Sound::stop() {
  playing = false;
  looping = false;
  fadeMs = 0;
  if (ready) player.stop();
}

void Sound::setVolume(int percent) {
  fadeMs = 0;
  volumeNow = constrain(percent, 0, 100);
  sendVolume();
}

void Sound::fadeTo(int percent, unsigned long ms) {
  if (ms == 0) { setVolume(percent); return; }
  fadeFrom = volumeNow;
  fadeTarget = constrain(percent, 0, 100);
  fadeStart = millis();
  fadeMs = ms;
}

int Sound::volume() {
  return volumeNow;
}

bool Sound::isPlaying() {
  return playing;
}

Track Sound::track() {
  return current;
}

bool Sound::hasPlayer() {
  return ready;
}

void Sound::startTrack(Track track) {
  current = track;
  playing = true;
  startedAt = millis();
  if (ready) player.playMp3Folder(track);   // plays /mp3/000N.mp3
}

void Sound::sendVolume() {
  int level = map(volumeNow, 0, 100, 0, MAX_LEVEL);
  if (level == sentLevel || !ready) return;
  player.volume(level);
  sentLevel = level;
}
