// Sound: DFPlayer Mini and speaker, with the board's buzzer as a backup.
//
// If the DFPlayer doesn't answer or has no SD card, alarm sounds become the
// buzzer's beep-beep-beep-beep, so the alarm can always be heard.
// Sleep sounds need the SD card; without it they don't play.
#pragma once

// Track numbers match the file names on the SD card: mp3/0001.mp3, mp3/0002.mp3, ...
// With no mp3 folder it falls back to the order the files were copied onto the card.
// Alarm sounds are 1 to 9, sleep sounds are 11 and up.
enum Track {
  TRACK_NONE = 0,

  TRACK_MORNING_JOY = 1,
  TRACK_SOFT_PLUCKS = 2,
  TRACK_LOFI = 3,
  TRACK_DREAMCORE = 4,
  TRACK_CHIME = 5,

  TRACK_WHITE_NOISE = 11,
  TRACK_BROWN_NOISE = 12,
  TRACK_RAIN = 13,
  TRACK_OCEAN = 14,
  TRACK_PINK_NOISE = 15,
  TRACK_FAN = 16,
  TRACK_THUNDERSTORM = 17,
  TRACK_CRICKETS = 18,
};

const Track FIRST_ALARM_TRACK = TRACK_MORNING_JOY;
const Track LAST_ALARM_TRACK = TRACK_CHIME;
const Track FIRST_SLEEP_TRACK = TRACK_WHITE_NOISE;
const Track LAST_SLEEP_TRACK = TRACK_CRICKETS;

inline bool isAlarmTrack(int track) { return track >= FIRST_ALARM_TRACK && track <= LAST_ALARM_TRACK; }
inline bool isSleepTrack(int track) { return track >= FIRST_SLEEP_TRACK && track <= LAST_SLEEP_TRACK; }

inline const char* trackName(Track track) {
  switch (track) {
    case TRACK_MORNING_JOY:  return "Morning Joy";
    case TRACK_SOFT_PLUCKS:  return "Soft Plucks";
    case TRACK_LOFI:         return "Lo-fi";
    case TRACK_DREAMCORE:    return "Dreamcore";
    case TRACK_CHIME:        return "Chime";
    case TRACK_WHITE_NOISE:  return "White noise";
    case TRACK_BROWN_NOISE:  return "Brown noise";
    case TRACK_RAIN:         return "Rain";
    case TRACK_OCEAN:        return "Ocean";
    case TRACK_PINK_NOISE:   return "Pink noise";
    case TRACK_FAN:          return "Fan";
    case TRACK_THUNDERSTORM: return "Thunderstorm";
    case TRACK_CRICKETS:     return "Crickets";
    default:                 return "None";
  }
}

class Sound {
public:
  bool begin();                  // true with the DFPlayer and an SD card; false means the buzzer stands in
  void update();                 // call every loop; keeps the buzzer beeping and notices when a track ends

  void play(Track track);        // play once
  void loop(Track track);        // repeat until stop()
  void stop();

  void setVolume(int percent);   // 0 to 100, right away (also cancels a fade)
  void fadeTo(int percent, unsigned long ms);   // slide the volume there over ms milliseconds
  int volume();                  // current volume, 0 to 100
  bool isPlaying();
  Track playingTrack();          // what is playing now, or TRACK_NONE
  bool usingBuzzer();            // true when there is no DFPlayer or no SD card

private:
  bool playerReady = false;
  bool playing = false;
  Track currentTrack = TRACK_NONE;
  bool repeating = false;
  unsigned long playRequestedAt = 0;
  int retriesLeft = 0;
  bool useMp3Folder = true;   // turns false if the card has no mp3 folder
  int volumePercent = 60;
  int sentLevel = -1;            // last 0 to 30 level sent to the DFPlayer

  // Fades
  int fadeFrom = 60;
  int fadeTarget = 60;
  unsigned long fadeStart = 0;
  unsigned long fadeMs = 0;

  unsigned long beepingSince = 0;
  bool buzzerIsOn = false;

  bool canPlay(Track track);
  void listenToPlayer();
  void startTrack(Track track);
  void retryIfMissed();
  void sendPlay(Track track);
  bool connectToPlayer();
  void startBuzzer();
  void updateBuzzer();
  void setBuzzer(bool on);
  void sendVolume();
};
