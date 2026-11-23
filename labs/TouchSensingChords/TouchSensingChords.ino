/* This program demonstrates touch sensing and buzzer */ 
#include <SSD1306Wire.h>
SSD1306Wire display(0x3c, SDA, SCL);

#define LED 2
#define BUZZER 17
#define B1 0

#define CHORD_PERIOD 75
#define CHORD_DELAY  50

#include "pitches.h"

enum {
  SINGLE_NOTE=0,
  MAJOR,
  MINOR,
  SEVEN,
  DIMINISHED,
  MAJOR_7,
  MINOR_7,
  NUM_STYLES
};

byte chord_style = SINGLE_NOTE;
char* style_names[] = {"Single", "Major", "Minor", "7th", "Diminished", "Major 7", "Minor 7"};

void setup() {
  pinMode(LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(B1, INPUT_PULLUP);
  
  ledcSetup(0, 5000, 8);
  ledcAttachPin(BUZZER, 0);
  
  display.init();
  display.flipScreenVertically();
  display.setFont(ArialMT_Plain_24);
  display.print(style_names[chord_style]);
  display.display();  
}

const int pins[] = {T0, T3, T4, T5, T6, T7, T8, T9};
int notes[] = {NOTE_C4, NOTE_D4, NOTE_E4, NOTE_F4, NOTE_G4, NOTE_A4, NOTE_B4, NOTE_C5};

#define TOUCH_THRESHOLD  25

void loop() {
  // scan all pins and detect the one that has the smallest capacitive sensing value
  int nPins = sizeof(pins) / sizeof(int);
  int i;
  int minvalue = 1000;
  int minindex = -1;
  for (int i = 0; i < nPins; i++) {
    int value = 0;
    // do average filter to smooth out noisy readings
    for(int k=0;k<5;k++) {
      value+= touchRead(pins[i]);
    }
    value/=5;
    if(value < minvalue) {
      minvalue = value;
      minindex = i;
    }
  }
  // if the value is below threshold, we've got a touch
  static int last_f = 0;
  if(minvalue < TOUCH_THRESHOLD) {
    digitalWrite(LED, HIGH);
    int f = notes[minindex];
    switch(chord_style) {
      case SINGLE_NOTE:
      {
        if(last_f != f) {
          // do not call ledcWriteTone again if we are on the same note
          last_f = f;
          ledcWriteTone(0, f);
          delay(CHORD_PERIOD);
        }
        break;
      }
      case MAJOR:
      {
        int chords[] = {f, f*1.25, f*1.5, f*2};
        sing_chords(chords, 4);
        break;
      }
      case MINOR:
      {
        int chords[] = {f, f*1.2, f*1.5, f*2};
        sing_chords(chords, 4);
        break;
      }      
      case SEVEN:
      {
        int chords[] = {f, f*1.25, f*1.5, f*1.8};
        sing_chords(chords, 4);
        break;
      }
      case DIMINISHED:
      {
        int chords[] = {f, f*1.2, f*1.44375, f*1.7325};
        sing_chords(chords, 4);
        break;
      }
      case MAJOR_7:
      {
        int chords[] = {f, f*1.25, f*1.5, f*1.875};
        sing_chords(chords, 4);
        break;
      }
      case MINOR_7:
      {
        int chords[] = {f, f*1.2, f*1.5, f*1.8};
        sing_chords(chords, 4);
        break;
      }                  
    }
  } else {
    last_f = 0;
    ledcWriteTone(0, 0);
    digitalWrite(LED, LOW);
  }

  static byte prev_state=1;
  static unsigned long prev_time=0;
  byte curr_state = digitalRead(B1);
  if(curr_state==0 && prev_state==1) {
    if(millis()>prev_time+50) { // 50 ms debounce
      prev_time=millis();
      chord_style = (chord_style+1)%NUM_STYLES; // increment chord style
      display.clear();
      display.drawString(0, 0, style_names[chord_style]);
      display.display();        
    }
  }
  prev_state=curr_state;
}

void sing_chords(int chords[], int k) {
  for(byte i=0;i<k;i++) {
    ledcWriteTone(0, chords[i]);
    delay(CHORD_PERIOD);
    ledcWriteTone(0, 0);
    delay(CHORD_DELAY);
  }
}
