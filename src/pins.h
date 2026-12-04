// Rise N Shine pin map (ESP32).
#pragma once

// From the labs
#define BUTTON      0    // B1, INPUT_PULLUP
#define LED         2    // on-board LED
#define BUZZER      17   // buzzer, ledcAttach(BUZZER, ...) in setup() (backup sound)
#define NEOPIXEL    25   // NeoPixel ring data
#define POT         36   // potentiometer (A0)
#define TRIG        5    // ultrasonic trigger
#define ECHO        16   // ultrasonic echo

// New for the project (check against the MakerBoard header before wiring)
#define LDR         32   // photoresistor, analog in (34 is B0 on the MakerBoard; 32 is ADC1, so it still reads with WiFi on)
#define TOUCH_PAD   T0   // capacitive touch pad (GPIO 4)
#define DFPLAYER_RX 27   // ESP32 receive  <- DFPlayer TX
#define DFPLAYER_TX 26   // ESP32 transmit -> DFPlayer RX

// I2C on the default pins, SDA 21 / SCL 22:
//   OLED   0x3C
//   AM2320 0x5C
