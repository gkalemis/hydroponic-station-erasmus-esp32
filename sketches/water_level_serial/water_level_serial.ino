#include <Arduino.h>

// --- Hardware Configuration ---
// The GPIO pin connected to the white wire of the float switch.
// The black wire must be connected to any GND pin.
#define WATER_LEVEL_PIN 2

void setup() {
  // Initialize the Serial Monitor
  Serial.begin(115200);
  delay(1000);

  // 1. ESP32-S3 Specific Pin Setup
  // CRITICAL STEP: Enable the ESP32's internal pull-up resistor.
  // This safely forces the pin to a default HIGH (3.3V) state when the switch is open.
  // Without this, the pin would "float" and read random electrical noise from the air.
  pinMode(WATER_LEVEL_PIN, INPUT_PULLUP);

    Serial.println("--- Isolated Diagnostic Test: Float Water Level Sensor ---");
    Serial.println("[INFO] Monitoring water level status...");
}

void loop() {
  // 1. Read Sensor State
  // Read the binary state of the mechanical switch (1 or 0)
  int sensorState = digitalRead(WATER_LEVEL_PIN);

    // 2. Evaluate and Output
    // Interpret the physical state based on INPUT_PULLUP logic:
    if (sensorState == LOW) {
      // LOW (0): The float magnet closed the switch, connecting the pin to GND.
      Serial.println("[STATUS] Circuit CLOSED: Water level is OK.");
    } else {
      // HIGH (1): The float magnet moved away, breaking the circuit (OPEN).
      // In our safety design, an open circuit triggers the alarm.
      Serial.println("[ALARM] Circuit OPEN: Water level is dangerously LOW!");
    }

    // Wait 1 second before the next reading
    delay(1000);
}
