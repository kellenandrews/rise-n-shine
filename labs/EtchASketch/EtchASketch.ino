#include <SSD1306Wire.h>

#define BACKWARD 34
#define FORWARD 35
#define AXIS 0

SSD1306Wire lcd(0x3c, SDA, SCL);

void setup() {
  lcd.init();
  lcd.flipScreenVertically();
  pinMode(BACKWARD, INPUT_PULLUP);
  pinMode(FORWARD, INPUT_PULLUP);
  pinMode(AXIS, INPUT_PULLUP);
}

int x=64;
int y=32;
void loop() {
  if (digitalRead(FORWARD) == LOW) {
    if (digitalRead(AXIS) == HIGH) {
      x = x + 1;
    } else {
      y = y + 1;
    }
  }
  if (digitalRead(BACKWARD) == LOW) {
    if (digitalRead(AXIS) == HIGH) {
      x = x - 1;
    } else {
      y = y - 1;
    }
  }

  lcd.setPixel(x, y);
  lcd.display();
  delay(50);
}
