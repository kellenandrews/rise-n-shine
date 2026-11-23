#include <SSD1306Wire.h>
#include "tdr_table.h"
SSD1306Wire lcd(0x3c, SDA, SCL);

#define POWER 2    // power pin to the sensor
#define TEMP  A10  // analog pin for reading the sensor

void setup() {
  pinMode(POWER, OUTPUT); // set up power pin as output
  digitalWrite(POWER, LOW);
  lcd.init(); // set up lcd
  lcd.flipScreenVertically();
  lcd.setFont(ArialMT_Plain_16);
  Serial.begin(115200);
}

#define K 10
// Return analog voltage in millivolt
double readMillivolt() {
  digitalWrite(POWER, HIGH); // power on
  delay(1); // delay slightly for voltage to stablize
  double avg = 0.0;
  for(byte i=0;i<K;i++) {
    avg += analogReadMilliVolts(TEMP); // read K times and take average
  }
  digitalWrite(POWER, LOW); // power off
  return avg/K;
}

/* ======================================
 * DO NOT MODIFY ANYTHING ABOVE THIS LINE
 * ======================================
 */

unsigned long getTDR() {
  double mv = readMillivolt();          
  return (unsigned long)(100000.0 * mv / (3300.0 - mv));
}

double getTemperature(unsigned long tdr) {
  int lower = 0, upper = NUMBER_TABLE_ELEMENTS - 1;
  while (lower <= upper) {
    int middle = (lower + upper) / 2;
    if (tdr == (unsigned long)tdr_table[middle][0]) return tdr_table[middle][1];
    else if ((unsigned long)tdr_table[middle][0] < tdr) lower = middle + 1;
    else upper = middle - 1;
  }
  return ((double)tdr - tdr_table[upper][0]) * (tdr_table[lower][1] - tdr_table[upper][1]) / (tdr_table[lower][0] - tdr_table[upper][0]) + tdr_table[upper][1];
}

void loop() {
  // display temperature value  
  lcd.clear();
  String text = "TDR: ";
  unsigned long tdr = getTDR();
  text += tdr;
  text += "ohm";
  lcd.drawString(0, 0, text);
  text = "Temp: ";
  text += getTemperature(tdr);
  text += "°C";
  lcd.drawString(0, 20, text);
  lcd.display();
  delay(500);
  Serial.println("========Test cases========");
  Serial.print(getTemperature(59954));  Serial.println("\tshould be 37.00");
  Serial.print(getTemperature(789056)); Serial.println("\tshould be -16.50");
  Serial.print(getTemperature(120000)); Serial.println("\tshould be 20.91");
}
