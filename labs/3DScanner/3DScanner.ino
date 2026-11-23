#include <Wire.h>
#include <SSD1306Wire.h>
#include <ESP32Servo.h>
#include <VL53L0X.h>
#include "font.h"

// Parameters
#define PHI_START   45
#define PHI_END     135
#define PHI_STEP    5

#define THETA_START 60
#define THETA_END   120
#define THETA_STEP  5

#define HIGH_ACCURACY false // set to true for high distance sensor accuracy

#define MAX_DISTANCE   500
#define ARM_LENGTH 30
#define SERVO1 23
#define SERVO2 18
#define BUTTON 0

// Create servo, distance sensor, lcd objects
Servo Phi;
Servo Theta;
VL53L0X sensor;
SSD1306Wire lcd(0x3c, SDA, SCL);

void stall() {
  while(true) { delay(1); } // an infinite loop to stall and wait for reset
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  lcd.init();
  lcd.flipScreenVertically(); // flip the screen
  lcd.setFont(Monospaced_plain_12);
  lcd.clear();
  lcd.drawString(0, 0, "Mini 3D Scanner");
  lcd.display();

  Phi.attach(SERVO1);  // setup servos
  Theta.attach(SERVO2);

  Phi.write(90); // write initial positions of servos
  Theta.write(90);

  lcd.drawString(0, 15, "Servo init done");
  lcd.display();

  bool sensor_detected = sensor.init();
  sensor.setTimeout(500);

  if(sensor_detected) {
    lcd.drawString(0, 30, "Sensor init done");
    lcd.display();
  } else {
    stall(); // stall here is we can't detect the distance sensor
  }

  lcd.drawString(0, 45, "Click B1 to start");
  lcd.display();

  pinMode(BUTTON, INPUT_PULLUP);
  while(digitalRead(BUTTON)) { delay(1); } // wait until button is pressed

  if(HIGH_ACCURACY)
    sensor.setMeasurementTimingBudget(200000); 

  Serial.println("");
  char params[100];
  // print out scan parameters
  sprintf(params, "# %d %d %d %d %d %d %d", PHI_START, PHI_END, PHI_STEP, THETA_START, THETA_END, THETA_STEP, HIGH_ACCURACY);
  Serial.println(params);
  Serial.println(F("# begin vertex data"));

  int p, t;
  int nt, np;
  show_progress_and_time(0, 0);
  unsigned long start_time = millis();
  for(t=THETA_START, nt=0;t<THETA_END;t+=THETA_STEP, nt++) {
    Theta.write(t);
    for(p=PHI_START, np=0;p<PHI_END;p+=PHI_STEP, np++) {
      Phi.write(p);
      if(p==PHI_START) delay(500); // when a new scan line begins, wait some time for motor to move
      else delay(PHI_STEP*5); // wait for motor to move
      
      float d = sensor.readRangeSingleMillimeters();
      if(d>MAX_DISTANCE || sensor.timeoutOccurred()) d=MAX_DISTANCE;
      float phi = p/180.f*3.14159f;
      float theta = t/180.f*3.14159f;
      float x = d*sin(theta)*cos(phi);
      float y = d*sin(theta)*sin(phi);
      float z = d*cos(theta);
      String vertex_line = "v ";
      vertex_line+=(x-ARM_LENGTH*sin(phi));
      vertex_line+=" ";
      vertex_line+=(y+ARM_LENGTH*cos(phi));
      vertex_line+=" ";
      vertex_line+=z;
      Serial.println(vertex_line);
    }
    show_progress_and_time((t-THETA_START)*100/(THETA_END-THETA_START), (millis()-start_time)/1000);
  }
  // reset servos to resting position
  Theta.write(90);
  Phi.write(90);
  show_progress_and_time(100, (millis()-start_time)/1000);
  lcd.drawString(0, 30, "Writing face data");
  lcd.display();

  Serial.println(F("# begin face data")); // last line of the output

  for(t=0;t<nt-1;t++) {
    for(p=0;p<np-1;p++) {
      int index=t*np+p+1;
      String face_line = "f ";
      face_line+=index;
      face_line+=" ";
      face_line+=(index+1);
      face_line+=" ";
      face_line+=(index+np+1);
      face_line+=" ";
      face_line+=(index+np);
      Serial.println(face_line);
      
    }
  }
  Serial.println(F("# end face data")); // last line of the output
  lcd.drawString(0, 45, "Scan complete");
  lcd.display();
  stall(); // scan is over, stall
}

void loop() {
  // loop function is empty since everything is done in the setup function
}

void show_progress_and_time(int progress, int time) {
  String text;
  lcd.clear();
  text = "Progress: ";
  text += progress;
  text += "%";
  lcd.drawString(0, 0, text);
  text = "Time:     ";
  text += time;
  text += "s";
  lcd.drawString(0, 15, text);
  lcd.display();
}