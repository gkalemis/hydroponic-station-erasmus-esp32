// Reconstructed from the handbook's incomplete serial-only pH listing.
#include <Arduino.h>
#include <Preferences.h>

#define PH_PIN 1

Preferences prefs;

float ph7Voltage = 1.65;       // default value
float ph4Voltage = 2.10;       // default value

String command = "";

float readVoltage() {
 long total = 0;
 const int samples = 30;

 for (int i = 0; i < samples; i++) {
   total += analogRead(PH_PIN);
   delay(10);
 }

 float adc = total / (float)samples;
 return adc * (3.3 / 4095.0);
}

float calculatePH(float voltage) {
 float slope = (7.0 - 4.0) / (ph7Voltage - ph4Voltage);
 float intercept = 7.0 - slope * ph7Voltage;

 return slope * voltage + intercept;
}

void loadCalibration() {


 prefs.begin("ph-calib", false);

 ph7Voltage = prefs.getFloat("ph7", 1.65);
 ph4Voltage = prefs.getFloat("ph4", 2.10);

 prefs.end();
}

void savePH7(float voltage) {
 prefs.begin("ph-calib", false);
 prefs.putFloat("ph7", voltage);
 prefs.end();

 ph7Voltage = voltage;
}

void savePH4(float voltage) {
 prefs.begin("ph-calib", false);
 prefs.putFloat("ph4", voltage);
 prefs.end();

 ph4Voltage = voltage;
}

void printHelp() {
  Serial.println();
  Serial.println("=== Calibration comands ===");
  Serial.println("enterph -> show instructions");
  Serial.println("calph7   -> calibrate with pH 7 solution");
  Serial.println("calph4   -> calibrate with pH 4 solution");
  Serial.println("showph   -> show actual calibration");
  Serial.println("resetph -> delete calibration");
  Serial.println("===========================");
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(PH_PIN, ADC_11db);
  loadCalibration();
  printHelp();
}

void loop() {
  if (Serial.available()) {
    command = Serial.readStringUntil('\n');
    command.trim();
    command.toLowerCase();

    if (command == "enterph") {
      printHelp();
    }
    else if (command == "calph7") {
      float v = readVoltage();
      savePH7(v);
      Serial.println("\n[SUCCESS] Calibration pH 7 saved");
      Serial.print("ph7Voltage = ");
      Serial.println(v, 3);
    }
    else if (command == "calph4") {
      float v = readVoltage();
      savePH4(v);
      Serial.println("\n[SUCCESS] Calibration pH 4 saved");
      Serial.print("ph4Voltage = ");
      Serial.println(v, 3);
    }
    else if (command == "showph") {
      Serial.println("\nActual Calibration:");
      Serial.print("pH 7 voltage: ");
      Serial.println(ph7Voltage, 3);
      Serial.print("pH 4 voltage: ");
      Serial.println(ph4Voltage, 3);
    }
    else if (command == "resetph") {
      prefs.begin("ph-calib", false);
      prefs.clear();
      prefs.end();

      ph7Voltage = 1.65;
      ph4Voltage = 2.10;

      Serial.println("\n[INFO] Calibration deleted. Restored defaults.");
    }
    else {
      Serial.println("\n[ERROR] Unknown command");
      printHelp();
    }
  }

  const float voltage = readVoltage();
  Serial.print("Voltage: ");
  Serial.print(voltage, 3);
  Serial.print(" V | pH: ");
  Serial.println(calculatePH(voltage), 2);
  delay(1000);
}
