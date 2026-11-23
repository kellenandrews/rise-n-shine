/* CICS256: Make
 * Final project: Rise N Shine
 */

#include <Arduino.h>
#include <Wire.h>
#include <SSD1306Wire.h>
#include <Adafruit_NeoPixel.h>
#include "pins.h"
#include "pitches.h"
#include "font.h"

SSD1306Wire lcd(0x3c, SDA, SCL);
Adafruit_NeoPixel ring(16, NEOPIXEL, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);

  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  ledcSetup(0, 5000, 8);
  ledcAttachPin(BUZZER, 0);

  ring.begin();
  ring.setBrightness(32);
  ring.clear();
  ring.show();

  lcd.init();
  lcd.flipScreenVertically();
  lcd.setFont(ArialMT_Plain_24);
  lcd.clear();
  lcd.drawString(0, 0, "Rise N Shine");
  lcd.display();
}

void loop() {
}
