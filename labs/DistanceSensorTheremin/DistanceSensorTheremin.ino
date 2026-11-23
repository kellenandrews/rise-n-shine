#include <SSD1306Wire.h>
SSD1306Wire lcd(0x3c, SDA, SCL);

#define TRIG 5
#define ECHO 16
#define BUTTON 0
#define BUZZER 17

void setup() {
  pinMode(BUTTON, INPUT_PULLUP); // set up button
  pinMode(TRIG, OUTPUT); // set up distance sensor pins
  pinMode(ECHO, INPUT);
  digitalWrite(TRIG, LOW);
  pinMode(BUZZER, OUTPUT); // setup buzzer
  ledcSetup(0, 10000, 20);
  ledcAttachPin(BUZZER, 0);
  lcd.init(); // set up lcd
  lcd.flipScreenVertically();
  lcd.setFont(ArialMT_Plain_16);
}

// read distance sensor, return in units of centimeters
float readDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10); // 10us pulse to start sensing
  digitalWrite(TRIG, LOW);
  unsigned long timeout=micros()+26233L; // timeout to prevent infinite loop
  while((digitalRead(ECHO)==LOW)&&(micros()<timeout));
  unsigned long start_time = micros();
  timeout=start_time+26233L;
  while((digitalRead(ECHO)==HIGH)&&(micros()<timeout));
  unsigned long lapse = micros() - start_time;
  return lapse*0.01716f;
}

/* ======================================
 * DO NOT MODIFY ANYTHING ABOVE THIS LINE
 * ======================================
 */
#define K 7  // queue size
float queue[K];
int qindex=0;

// return the average of the K most recent frequency values in the queue
float getAverage() {
  float sum = 0;
  for(int i = 0; i < K; i++) {
    sum += queue[i];
  }
  return sum / K;
}

void loop() {
  float dist = readDistance();
  // Linear map [5cm, 35cm] -> [220Hz, 880Hz]:
  //   a = (880-220)/(35-5) = 22 Hz/cm,  b = 220 - 22*5 = 110 Hz
  int freq = 22 * dist + 110;
  // Only queue plausible readings. A missed echo reads ~0cm and an
  // out-of-range ping reads ~450cm; either poisons the average for K cycles.
  if(dist > 2 && dist < 60) {
    queue[qindex] = freq;        // overwrite the oldest value
    qindex = (qindex + 1) % K;   // advance, wrapping back to the start
  }
  if(digitalRead(BUTTON)==0) { // if middle button is pressed
    // Step 3: play the smoothed (running average) frequency
    ledcWriteTone(0, getAverage());
    delay(25);
  }
  else {
    ledcWriteTone(0, 0);
  }
  /* The code below displays distance and frequency to LCD
   * No need to modify the code below */
  lcd.clear();
  String text = "Dist: ";
  text += dist;
  text += "cm";
  lcd.drawString(0, 0, text);
  text = "Freq: ";
  text += freq;
  text += "Hz";
  lcd.drawString(0, 20, text);
  lcd.display();
}
