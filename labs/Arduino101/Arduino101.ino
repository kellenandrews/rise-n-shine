/* CICS256: Make
 * Arduino 101
  */

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#define NEOP 25
#define BUZZERP 17
#define BUTTON 0

Adafruit_NeoPixel pixel(1, NEOP, NEO_GRB + NEO_KHZ800);

void setup(){
    pixel.begin();
    pixel.setBrightness(128);

    pinMode(BUTTON, INPUT_PULLUP);
    pinMode(BUZZERP, OUTPUT);
}

void loop(){
    // pixel.setPixelColor(0, pixel.Color(128,0,128));
    // pixel.show();
    // delay(2000);
    // pixel.setPixelColor(0, pixel.Color(0,128,0));
    // pixel.show();
    // delay(500);

    if(digitalRead(BUTTON) == 0) {
        digitalWrite(BUZZERP, HIGH);
        delay(1);
        digitalWrite(BUZZERP, LOW);
        delay(1);
    }
}

