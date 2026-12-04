#include <Arduino.h>
#include <DFRobotDFPlayerMini.h>
#include "sound.h"
#include "pins.h"

// The DFPlayer talks over the ESP32's second serial port.
static HardwareSerial playerSerial(2);
static DFRobotDFPlayerMini player;
const int PLAYER_BAUD = 9600;
const int PLAYER_MAX_VOLUME = 30;   // the DFPlayer's volume goes 0 to 30

// Cheap DFPlayers miss a command that comes right after another one, so we leave a gap,
// and if a play command is missed anyway, we send it again.
const unsigned long COMMAND_GAP_MS = 100;
const unsigned long RETRY_WINDOW_MS = 2000;   // an error this soon after "play" means it was missed
const int MAX_RETRIES = 2;

// The buzzer's alarm pattern: four quick beeps, then a pause, over and over.
//   beep . beep . beep . beep . . . . . . .
const int BUZZER_CHANNEL = 0;
const int BEEP_HZ = 2000;
const unsigned long BEEP_MS = 100;            // each beep, and each gap between beeps
const int BEEPS_PER_ROUND = 4;
const unsigned long PAUSE_MS = 700;           // quiet time after the four beeps
const unsigned long BEEPING_MS = BEEPS_PER_ROUND * 2 * BEEP_MS;
const unsigned long ROUND_MS = BEEPING_MS + PAUSE_MS;


bool Sound::begin() {
  ledcSetup(BUZZER_CHANNEL, BEEP_HZ, 8);   // this project's ESP32 core (2.0.x) uses channel numbers
  ledcAttachPin(BUZZER, BUZZER_CHANNEL);
  setBuzzer(false);

  playerSerial.begin(PLAYER_BAUD, SERIAL_8N1, DFPLAYER_RX, DFPLAYER_TX);
  return connectToPlayer();
}

// Starts the DFPlayer and checks the SD card. Also used to try again later, so a player
// that wasn't ready when the board booted doesn't leave the alarm on the buzzer for good.
bool Sound::connectToPlayer() {
  bool ready = player.begin(playerSerial);   // false if it doesn't answer or has no SD card

  // The card can take a moment to load after a reset. If the player answered, check again.
  bool playerAnswered = player.readType() != TimeOut;
  if (!ready && playerAnswered) {
    delay(1500);
    ready = player.readFileCounts() > 0;
  }

  playerReady = ready;
  if (!playerAnswered) Serial.println("Sound: no answer from the DFPlayer (check 5V, GND, and the wires on 26 / 27)");
  else if (!ready) Serial.println("Sound: the DFPlayer answered but can't read the SD card (FAT32? pushed in?)");

  // Give the player a second to finish starting up. A command sent too early gets half-read,
  // and then the player throws away the next command too (the first sound would never play).
  if (playerReady) delay(1000);

  sentLevel = -1;   // a restarted player has forgotten its volume, so send it again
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

  if (playerReady) listenToPlayer();
  if (playing && usingBuzzer()) updateBuzzer();
}

// The DFPlayer's error codes, in words.
static const char* playerErrorName(int code) {
  switch (code) {
    case Busy:             return "busy (SD card not found, or still starting)";
    case Sleeping:         return "sleeping";
    case SerialWrongStack: return "garbled command";
    case CheckSumNotMatch: return "garbled command (bad checksum)";
    case FileIndexOut:     return "no file with that number";
    case FileMismatch:     return "can't find that file (are all 13 on the card?)";
    case Advertise:        return "advert error";
    default:               return "unknown error";
  }
}

// Prints anything the DFPlayer says back, and notices when a track ends.
void Sound::listenToPlayer() {
  if (!player.available()) return;

  uint8_t type = player.readType();
  int value = player.read();
  switch (type) {
    case DFPlayerPlayFinished:
      Serial.printf("Sound: DFPlayer finished a track (file %d)\n", value);
      if (!playing) break;
      if (repeating) {
        Serial.printf("Sound: starting %s again\n", trackName(currentTrack));
        startTrack(currentTrack);
      } else {
        playing = false;
        currentTrack = TRACK_NONE;
      }
      break;
    case DFPlayerError:        Serial.printf("Sound: DFPlayer error: %s\n", playerErrorName(value)); break;
    case DFPlayerCardRemoved:  Serial.println("Sound: SD card removed"); break;
    case DFPlayerCardInserted: Serial.println("Sound: SD card inserted"); break;
    case DFPlayerCardOnline:   Serial.println("Sound: SD card ready"); break;
    // TimeOut only means the player didn't confirm a command. Cheap players often don't,
    // even when they did what they were told, so it isn't worth printing or acting on.
    case WrongStack:           Serial.println("Sound: garbled reply from the DFPlayer (check the wires on 26 / 27)"); break;
    default: break;
  }

  bool noMp3Folder = type == DFPlayerError && value == FileMismatch && useMp3Folder;
  if (noMp3Folder) {
    Serial.println("Sound: no mp3 folder on the card, so playing files in the order they were copied");
    useMp3Folder = false;
    startTrack(currentTrack);
    return;
  }
  if (type == DFPlayerError) retryIfMissed();
}

// Without an mp3 folder, the DFPlayer numbers the files in the order they were copied on.
// If they were copied in name order: 0001-0005 are files 1-5, then 0011-0018 are files 6-13.
static int fileInCopyOrder(Track track) {
  if (isSleepTrack(track)) return track - FIRST_SLEEP_TRACK + LAST_ALARM_TRACK + 1;
  return track;
}

// Sends the play command, and remembers when, so a missed one can be sent again.
void Sound::startTrack(Track track) {
  delay(COMMAND_GAP_MS);
  sendPlay(track);
  playRequestedAt = millis();
  retriesLeft = MAX_RETRIES;
}

// In the mp3 folder the player finds a file by its name (mp3/0004.mp3), so the order doesn't matter.
void Sound::sendPlay(Track track) {
  if (useMp3Folder) {
    Serial.printf("Sound: asking for mp3/%04d.mp3\n", track);
    player.playMp3Folder(track);
  } else {
    Serial.printf("Sound: asking for file %d in copy order\n", fileInCopyOrder(track));
    player.play(fileInCopyOrder(track));
  }
}

// If the player complained right after a play command, it probably missed it. Send it again.
void Sound::retryIfMissed() {
  bool justAskedToPlay = playing && millis() - playRequestedAt < RETRY_WINDOW_MS;
  if (!justAskedToPlay || retriesLeft == 0) return;

  retriesLeft--;
  Serial.println("Sound: the DFPlayer missed it, asking again");
  delay(COMMAND_GAP_MS);
  sendPlay(currentTrack);
  playRequestedAt = millis();
}


void Sound::play(Track track) {
  if (usingBuzzer()) connectToPlayer();
  if (!canPlay(track)) {
    Serial.printf("Sound: can't play %s without the SD card\n", trackName(track));
    return;
  }
  playing = true;
  repeating = false;
  currentTrack = track;

  if (usingBuzzer()) {
    Serial.println("Sound: beeping the buzzer once (no DFPlayer)");
    startBuzzer();
    return;
  }
  Serial.printf("Sound: playing %s once at %d%%\n", trackName(track), volumePercent);
  startTrack(track);
}

void Sound::loop(Track track) {
  if (usingBuzzer()) connectToPlayer();
  if (!canPlay(track)) {
    Serial.printf("Sound: can't play %s without the SD card\n", trackName(track));
    return;
  }
  playing = true;
  repeating = true;
  currentTrack = track;

  if (usingBuzzer()) {
    Serial.println("Sound: beeping the buzzer on repeat (no DFPlayer)");
    startBuzzer();
    return;
  }
  Serial.printf("Sound: looping %s at %d%%\n", trackName(track), volumePercent);
  startTrack(track);   // listenToPlayer() starts it again each time it finishes
}

void Sound::stop() {
  Serial.printf("Sound: stopped %s\n", trackName(currentTrack));
  playing = false;
  repeating = false;
  currentTrack = TRACK_NONE;

  if (usingBuzzer()) {
    setBuzzer(false);
    return;
  }
  delay(COMMAND_GAP_MS);
  player.stop();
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

  if (on) ledcWriteTone(BUZZER_CHANNEL, BEEP_HZ);
  else ledcWrite(BUZZER_CHANNEL, 0);
}
