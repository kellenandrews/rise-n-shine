#include <Arduino.h>
#include <DFRobotDFPlayerMini.h>
#include "sound.h"
#include "pins.h"

// The DFPlayer talks over the ESP32's second serial port.
static HardwareSerial playerSerial(2);
static DFRobotDFPlayerMini player;
const int PLAYER_BAUD = 9600;
const int PLAYER_MAX_VOLUME = 30;   // the DFPlayer's volume goes 0 to 30

// The buzzer's alarm pattern: four quick beeps, then a pause, over and over.
//   beep . beep . beep . beep . . . . . . .
const int BEEP_HZ = 2000;
const unsigned long BEEP_MS = 100;            // each beep, and each gap between beeps
const int BEEPS_PER_ROUND = 4;
const unsigned long PAUSE_MS = 700;           // quiet time after the four beeps
const unsigned long BEEPING_MS = BEEPS_PER_ROUND * 2 * BEEP_MS;
const unsigned long ROUND_MS = BEEPING_MS + PAUSE_MS;


bool Sound::begin() {
  ledcAttach(BUZZER, BEEP_HZ, 8);   // ESP32 core 3.x and later: by pin, no channel numbers
  setBuzzer(false);

  playerSerial.begin(PLAYER_BAUD, SERIAL_8N1, DFPLAYER_RX, DFPLAYER_TX);
  playerReady = player.begin(playerSerial);   // false if it doesn't answer or has no SD card
  setVolume(volumePercent);
  return playerReady;
}

void Sound::update() {
  // Volume fade: work out where it should be now. sendVolume() only talks to the DFPlayer when the level changes.
  if (fadeMs > 0) {
    unsigned long elapsed = millis() - fadeStart;
    if (elapsed >= fadeMs) {
      volumePercent = fadeTarget;
      fadeMs = 0;
    } else {
      volumePercent = fadeFrom + (long)(fadeTarget - fadeFrom) * (long)elapsed / (long)fadeMs;
    }
    sendVolume();
  }

  if (!playing) return;

  if (usingBuzzer()) {
    updateBuzzer();
    return;
  }

  bool trackEnded = player.available() && player.readType() == DFPlayerPlayFinished;
  if (trackEnded && !repeating) {
    playing = false;
    currentTrack = TRACK_NONE;
  }
}


void Sound::play(Track track) {
  if (!canPlay(track)) return;
  playing = true;
  repeating = false;
  currentTrack = track;

  if (usingBuzzer()) {
    startBuzzer();
    return;
  }
  player.disableLoop();
  player.playMp3Folder(track);
}

void Sound::loop(Track track) {
  if (!canPlay(track)) return;
  playing = true;
  repeating = true;
  currentTrack = track;

  if (usingBuzzer()) {
    startBuzzer();
    return;
  }
  player.playMp3Folder(track);
  player.enableLoop();   // repeat the track that just started
}

void Sound::stop() {
  playing = false;
  repeating = false;
  currentTrack = TRACK_NONE;

  if (usingBuzzer()) setBuzzer(false);
  else player.stop();
}


void Sound::setVolume(int percent) {
  fadeMs = 0;
  volumePercent = constrain(percent, 0, 100);
  sendVolume();
}

void Sound::fadeTo(int percent, unsigned long ms) {
  if (ms == 0) { setVolume(percent); return; }
  fadeFrom = volumePercent;
  fadeTarget = constrain(percent, 0, 100);
  fadeStart = millis();
  fadeMs = ms;
}

int Sound::volume() {
  return volumePercent;
}

void Sound::sendVolume() {
  int level = volumePercent * PLAYER_MAX_VOLUME / 100;
  if (!playerReady || level == sentLevel) return;
  player.volume(level);
  sentLevel = level;
}

bool Sound::isPlaying() {
  return playing;
}

Track Sound::playingTrack() {
  return currentTrack;
}

bool Sound::usingBuzzer() {
  return !playerReady;
}

// The buzzer can stand in for an alarm, but beeping all night is no sleep sound.
bool Sound::canPlay(Track track) {
  return !(usingBuzzer() && isSleepTrack(track));
}


// ---------- the buzzer ----------

void Sound::startBuzzer() {
  beepingSince = millis();
  updateBuzzer();
}

// Works out from the clock where we are in the pattern, so nothing has to wait.
void Sound::updateBuzzer() {
  unsigned long elapsed = millis() - beepingSince;

  bool finishedOnce = elapsed >= ROUND_MS;
  if (finishedOnce && !repeating) {
    stop();
    return;
  }

  unsigned long intoRound = elapsed % ROUND_MS;
  bool inBeepingPart = intoRound < BEEPING_MS;
  bool onABeep = (intoRound / BEEP_MS) % 2 == 0;   // beep, gap, beep, gap, ...
  bool muted = volumePercent == 0;

  setBuzzer(inBeepingPart && onABeep && !muted);
}

void Sound::setBuzzer(bool on) {
  if (on == buzzerIsOn) return;   // only touch the hardware when something changes
  buzzerIsOn = on;

  if (on) ledcWriteTone(BUZZER, BEEP_HZ);
  else ledcWrite(BUZZER, 0);
}
