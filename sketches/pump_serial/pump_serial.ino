#include <Arduino.h>

// --- Hardware Configuration ---
// The GPIO pin connected to the relay controlling the peristaltic pump
#define PUMP_PIN 11

// --- Relay Logic (Active-High) ---
// relay module activate the circuit when the signal is HIGH
#define PUMP_ON HIGH
#define PUMP_OFF LOW

void setup() {
  // Initialize the Serial Monitor
  Serial.begin(115200);
  delay(1000);

    // Configure the relay pin as an output
    pinMode(PUMP_PIN, OUTPUT);

    // SAFETY FIRST:
    // Immediately write LOW to ensure the pump is OFF when the ESP32 boots up.
    // Without this, the relay might briefly trigger during the boot process.
    digitalWrite(PUMP_PIN, PUMP_OFF);

    Serial.println("--- Isolated Diagnostic Test: Motor Only ---");
    Serial.println("[INFO] Sending 3-second pulses to the relay.");
}

void loop() {
  // 1. Turn Pump ON
  Serial.println("[STATUS] Motor ON   >>>");
  digitalWrite(PUMP_PIN, PUMP_ON);

    // Run the motor for 3 seconds
    delay(3000);

    // 2. Turn Pump OFF
    Serial.println("[STATUS] Motor OFF |||");
    digitalWrite(PUMP_PIN, PUMP_OFF);

    // Wait for 5 seconds before the next cycle
    Serial.println("Waiting 5 seconds...\n");
    delay(5000);
}
