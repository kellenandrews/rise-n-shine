// Pin map carried over from the CICS 256 labs.
#pragma once

#define BUTTON   0    // B1, INPUT_PULLUP (Arduino101, TouchSensingChords, 3DScanner)
#define LED      2    // on-board LED (TouchSensingChords)
#define BUZZER   17   // buzzer, ledc channel 0 (TouchSensingChords, DistanceSensorTheremin)
#define NEOPIXEL 25   // NeoPixel data (Arduino101, RingDemo)
#define POT      A0   // potentiometer (OLEDDemo, RingDemo)
#define TRIG     5    // ultrasonic trigger (DistanceSensorTheremin)
#define ECHO     16   // ultrasonic echo (DistanceSensorTheremin)
#define SERVO1   23   // servo (3DScanner)
#define SERVO2   18   // servo (3DScanner)
#define TEMP     A10  // analog temperature sensor (AnalogTemperatureSensor)

// OLED is I2C at 0x3c on the default SDA/SCL pins.
// Touch pads: T0, T3, T4, T5, T6, T7, T8, T9 (threshold 25 in the labs).
