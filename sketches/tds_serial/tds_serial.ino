#include <Arduino.h>
#include <EEPROM.h>
#include <GravityTDS.h>

// --- Hardware Configuration ---
#define TDS_PIN 4

// --- Global Variables ---
GravityTDS gravityTds;

// Factor used to align the sensor reading with a reference meter
const float calibrationFactor = 1.20;

// Default temperature for compensation
float currentTemperature = 18.3;

// --- Non-Blocking Timer Settings ---
unsigned long lastReadTime = 0;
const unsigned long READ_INTERVAL = 1000; // Output data every 1000ms

void setup() {
  // Initialize the Serial Monitor
  Serial.begin(115200);
  delay(1000);

    // 1. ESP32-S3 Specific ADC & EEPROM Setup
    // EEPROM is required by GravityTDS to store/read calibration data.
    EEPROM.begin(64);
    analogReadResolution(12);
    analogSetPinAttenuation(TDS_PIN, ADC_11db);

    // 2. Initialize Gravity TDS Library
    gravityTds.setPin(TDS_PIN);
    gravityTds.setAref(3.3f);        // ESP32 internal reference voltage
    gravityTds.setAdcRange(4096.0f); // 12-bit ADC range specific to the ESP32-S3
    gravityTds.begin();

    Serial.println("--- Isolated Diagnostic Test: GravityTDS Sensor ---");
}

void loop() {
  // 1. CONTINUOUS SAMPLING
  // This must run constantly without delays. The library captures multiple
  // samples in the background to calculate a stable median value.
  gravityTds.setTemperature(currentTemperature);
  gravityTds.update();



    // 2. TIMED EXECUTION
    // Only process and print the results every 1 second
    if (millis() - lastReadTime >= READ_INTERVAL) {
      lastReadTime = millis();

        // Get the base median value from the library
        float baseTds = gravityTds.getTdsValue();

        // Apply our custom calibration factor
        float tdsFinal = baseTds * calibrationFactor;

        // Calculate Electrical Conductivity (EC) in uS/cm
        // Standard conversion factor: TDS (ppm) = EC (uS/cm) * 0.5
        float microsiemens = tdsFinal / 0.5;

        // Output to Serial Monitor
        Serial.print("Temp: ");
        Serial.print(currentTemperature, 1);
        Serial.print(" C | TDS: ");
        Serial.print(tdsFinal, 0);
        Serial.print(" ppm | EC: ");
        Serial.print(microsiemens, 0);
        Serial.println(" uS/cm");
    }
}
