#include <Arduino.h>
#include <Wire.h>
#include "Adafruit_AS726x.h"

// --- I2C Pins for ESP32-S3 ---
#define I2C_SDA 8
#define I2C_SCL 9

// --- Component Instances ---
Adafruit_AS726x ams;

// --- Non-Blocking Timer Settings ---
unsigned long lastReadTime = 0;
const unsigned long READ_INTERVAL = 2000; // Read every 2 seconds

void setup() {
  // Initialize the Serial Monitor
  Serial.begin(115200);
  delay(1000);

  // 1. Initialize the I2C Bus with your specific pins
  Wire.begin(I2C_SDA, I2C_SCL);

  Serial.println("--- Isolated Diagnostic Test: AS7262 Spectral Sensor ---");
  Serial.println("[INFO] Booting sensor...");

  // 2. Initialize the Sensor
  // We pass the &Wire object so it knows to use pins 8 and 9
  if (!ams.begin(&Wire)) {
    Serial.println("[ERROR] AS7262 not found! Check wiring to pins 8 (SDA) and 9 (SCL).");
    for(;;); // Halt execution if sensor is not found
  }



    Serial.println("[ OK ] AS7262 Spectral Sensor Initialized.");

    // OPTIONAL: Turn on the onboard LED to illuminate the target
    // ams.setDrvCurrent(LIMIT_12_5MA);
    // ams.drvOn();
}

void loop() {
  // TIMED EXECUTION (Polls sensor every 2 seconds)
  if (millis() - lastReadTime >= READ_INTERVAL) {
    lastReadTime = millis();

        // 1. Tell the sensor to start taking a measurement
        ams.startMeasurement();

        // 2. Wait for the data to be ready
        bool isReady = false;
        while (!isReady) {
          delay(5);
          isReady = ams.dataReady();
        }

        // 3. Create an array to hold the 6 colors
        uint16_t sensorValues[AS726x_NUM_CHANNELS];

        // 4. Fill the array with the raw data from the sensor
        ams.readRawValues(sensorValues);

        // 5. Output to Serial Monitor using Adafruit's index mapping
        Serial.println("\n[STATUS] Spectral Reading (Raw Values):");
        Serial.print("Violet (450nm): "); Serial.println(sensorValues[AS726x_VIOLET]);
        Serial.print("Blue   (500nm): "); Serial.println(sensorValues[AS726x_BLUE]);
        Serial.print("Green (550nm): "); Serial.println(sensorValues[AS726x_GREEN]);
        Serial.print("Yellow (570nm): "); Serial.println(sensorValues[AS726x_YELLOW]);
        Serial.print("Orange (600nm): "); Serial.println(sensorValues[AS726x_ORANGE]);
        Serial.print("Red    (650nm): "); Serial.println(sensorValues[AS726x_RED]);
    }
}
