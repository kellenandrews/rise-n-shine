#include <Arduino.h>

const int NUM_KEYS = 8;
const int TOUCH_PINS[NUM_KEYS] = {T0, T3, T4, T5, T6, T7, T8, T9};
const int TOUCH_THRESHOLD = 25;
const long BAUD_RATE = 115200;

byte previousKeys = 0;

bool isTouched(int pin) {
  return touchRead(pin) < TOUCH_THRESHOLD;
}

byte readAllKeys() {
  byte keys = 0;
  for (int i = 0; i < NUM_KEYS; i++) {
    if (isTouched(TOUCH_PINS[i])) {
      bitSet(keys, i);
    }
  }
  return keys;
}

void setup() {
  Serial.begin(BAUD_RATE);
}

void loop() {
  byte currentKeys = readAllKeys();

  if (currentKeys != previousKeys) {
    Serial.write(currentKeys);
    previousKeys = currentKeys;
  }

  delay(10);
}