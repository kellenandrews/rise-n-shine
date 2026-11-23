#include <SSD1306Wire.h>

#define POT A0

SSD1306Wire lcd(0x3c, SDA, SCL);

void setup() {
  lcd.init();
  lcd.flipScreenVertically();
  lcd.setFont(ArialMT_Plain_16); // switch to big font
}

void loop() {
  int value = analogRead(POT)/32;
  int radius = map(value, 0, 127, 1, 30);

  lcd.clear();
  lcd.drawString(0,0, String(value));
  
  lcd.drawCircle(64,32,30);
  lcd.fillCircle(64,32,radius);
  
  lcd.display();
}
