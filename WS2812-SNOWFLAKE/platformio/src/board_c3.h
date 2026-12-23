// Board support for the Snowflake C3: the version of the flake with an ESP32-C3 on its back and a
// USB-C socket at the top. Unlike a XIAO wired to the pads, the LEDs here only work once firmware
// has done two things:
//
// - Turned on the USB power switch (GPIO7) that feeds the LED supply rail from the USB-C socket.
//   It is off at power-up. Turn it on only while a USB source is present (seen on the CC pins),
//   otherwise a supply on the 5V pad would feed back out of the USB-C socket.
// - Enabled the 5 V level shifter in front of the LED data line (GPIO6, active low). Until then
//   the shifter leaves the DIN pad free for an external controller.
//
// Pins: GPIO3/4 CC1/CC2 sense (through 10k), GPIO5 switch FAULT (low = tripped), GPIO6 shifter
// enable, GPIO7 switch enable, GPIO9 BOOT button, GPIO10 LED data. GPIO0/1/20/21 are unconnected.
//
// A status line is printed over the USB serial port every 2 seconds.
#pragma once
#include <Arduino.h>

namespace board {
const int CC1 = 3, CC2 = 4, FAULT = 5, OE_N = 6, SW_EN = 7;

// Voltage on whichever CC pin the USB source pulls up; under 0.2 V means no USB source.
inline int ccMv() { return max(analogReadMilliVolts(CC1), analogReadMilliVolts(CC2)); }

// Call before starting the LED driver: switch off, shifter disabled, unused pins driven low.
inline void begin() {
  pinMode(SW_EN, OUTPUT); digitalWrite(SW_EN, LOW);
  pinMode(OE_N, OUTPUT); digitalWrite(OE_N, HIGH);
  for (int p : {0, 1, 20, 21}) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }
  pinMode(FAULT, INPUT);
  analogSetAttenuation(ADC_11db);
  Serial.begin(115200);
}

// Call from loop(): the switch follows the USB source, and the shifter is enabled on the first call
// (by then the LED driver is running and holding the data line low).
inline void poll() {
  static uint32_t last = 0, lastLog = 0;
  static bool on = false, shifter = false;
  uint32_t now = millis();
  if (now - last < 100) return;
  last = now;
  int cc = ccMv();
  bool usb = cc > 200;
  if (usb != on) {
    on = usb;
    digitalWrite(SW_EN, on ? HIGH : LOW);
    Serial.printf("[board] CC %d mV: USB switch %s\n", cc, on ? "ON" : "OFF");
  }
  if (!shifter) { digitalWrite(OE_N, LOW); shifter = true; }
  if (now - lastLog > 2000) {
    lastLog = now;
    // temp is the ESP32-C3's own on-chip sensor: uncalibrated, and it reads the chip, not the LEDs.
    Serial.printf("[board] cc=%dmV switch=%s fault=%s chip_temp=%.1fC\n", cc, on ? "on" : "off",
                  digitalRead(FAULT) ? "ok" : "LOW", temperatureRead());
  }
}
}  // namespace board
