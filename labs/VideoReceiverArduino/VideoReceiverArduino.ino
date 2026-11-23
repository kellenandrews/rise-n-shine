/* This program demonstrates streaming video frames
 * from Processing to Arduino.
 */ 
#include <SSD1306Wire.h>
#define BAUD_RATE 460800 // use faster serial baud rate to improve speed
SSD1306Wire lcd(0x3c, SDA, SCL); // create display object
uint8_t *buffer; // pointer to the LCD's software buffer
void setup() {
  lcd.init(); // init LCD
  lcd.flipScreenVertically();
  lcd.setFont(ArialMT_Plain_16);
  lcd.clear();
  lcd.drawString(0, 20, "Waiting for video...");
  lcd.display();
  buffer = lcd.buffer;  // get direct pointer to the LCD's software buffer
  Serial.begin(BAUD_RATE); // set Serial baud rate
}

byte frame_header[4]; // buffer to store frame header
void loop() {
  if(Serial.available()) {
    Serial.readBytes(frame_header, 4);
    byte i;
    for(i=0;i<4;i++) {
      if(frame_header[i]!=i+61) break;  // verify frame header, should be 61,62,63,64
    }
    if(i==4) {  // valid frame header received
      Serial.readBytes(buffer, 1024); // read entire 1K bytes directly into LCD buffer
      lcd.display();  // push software buffer to screen
    }
  }
}
