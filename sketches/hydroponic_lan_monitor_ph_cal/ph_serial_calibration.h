#pragma once

#include <Arduino.h>
#include <DFRobot_ESP_PH_WITH_ADC.h>
#include <string.h>

// The website and calibration use the same averaged GPIO voltage in mV.
inline float readPhMillivolts(int pin) {
  long totalMv = 0;
  for (int i = 0; i < 10; ++i) totalMv += analogReadMilliVolts(pin);
  return totalMv / 10.0f;
}

class PhSerialCalibration {
public:
  void poll(DFRobot_ESP_PH_WITH_ADC& sensor, int pin, float temperature) {
    // Limit serial work per loop so the local web server stays responsive.
    for (int i = 0; i < 32 && Serial.available() > 0; ++i) {
      const int input = Serial.read();
      if (input < 0) return;
      if (input == '\n' || input == '\r') {
        if (!overflow && length != 0) {
          command[length] = '\0';
          dispatch(sensor, pin, temperature);
        }
        length = 0;
        overflow = false;
      } else if (length < sizeof(command) - 1) {
        command[length++] = input >= 'a' && input <= 'z'
                            ? char(input - 'a' + 'A') : char(input);
      } else {
        overflow = true;
      }
    }
  }

  bool active() const { return inCalibration; }
  bool hasPendingInput() const { return length != 0 || overflow; }

private:
  void dispatch(DFRobot_ESP_PH_WITH_ADC& sensor, int pin, float temperature) {
    const bool enter = strcmp(command, "ENTERPH") == 0;
    const bool capture = strcmp(command, "CALPH") == 0;
    const bool exit = strcmp(command, "EXITPH") == 0;
    if (!enter && !capture && !exit) return;
    if (!enter && !inCalibration) {
      Serial.println("Send ENTERPH first.");
      return;
    }

    const float voltage = readPhMillivolts(pin);
    Serial.print("pH probe (mV): ");
    Serial.println(voltage, 1);
    sensor.calibration(voltage, temperature, command);
    inCalibration = !exit;
  }

  char command[16]{};
  size_t length = 0;
  bool overflow = false;
  bool inCalibration = false;
};
