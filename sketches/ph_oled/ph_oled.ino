#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_GFX.h>



#include <Adafruit_SSD1306.h>

// --- I2C Pins for ESP32-S3 (OLED) ---
#define I2C_SDA 8
#define I2C_SCL 9

// --- OLED Display Configuration ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// --- Hardware Configuration ---
#define PH_PIN 1

// --- Component Instances ---
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Preferences prefs;

// --- Global Variables & Calibration ---
float ph7Voltage = 1.65;   // default value
float ph4Voltage = 2.10;   // default value
String command = "";

// --- Non-Blocking Timer Settings ---
unsigned long lastDisplayTime = 0;
const unsigned long DISPLAY_INTERVAL = 1000;

// ==========================================
// FUNÇÕES DE LEITURA E MATEMÁTICA
// ==========================================

float readVoltage() {
  long total = 0;
  const int samples = 30;

    for (int i = 0; i < samples; i++) {
      total += analogRead(PH_PIN);
      delay(2); // Reduced delay to prevent blocking the main loop
    }

    float adc = total / (float)samples;
    return adc * (3.3 / 4095.0);
}

float calculatePH(float voltage) {
  float slope = (7.0 - 4.0) / (ph7Voltage - ph4Voltage);
  float intercept = 7.0 - slope * ph7Voltage;

    return slope * voltage + intercept;
}

// ==========================================
// FUNÇÕES DE CALIBRAÇÃO (PREFERENCES)
// ==========================================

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

// ==========================================
// SETUP & LOOP
// ==========================================

void setup() {
  Serial.begin(115200);
  delay(1000);

    // 1. ESP32 ADC Setup
    analogReadResolution(12);
    analogSetPinAttenuation(PH_PIN, ADC_11db); // Allows 3v3 V

    // 2. Load Memory
    loadCalibration();

    // 3. Initialize I2C Bus and OLED
    Wire.begin(I2C_SDA, I2C_SCL);
    if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
      Serial.println(F("[ERROR] SSD1306 OLED allocation failed"));
      for(;;);
    }

    // Show Boot Screen
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 20);
    display.println("Init pH Sensor...");
    display.display();
    delay(1500);



    Serial.println("--- Water pH Monitoring System Active ---");
    printHelp();
}

void loop() {
  // 1. LISTENER DE COMANDOS (Corre constantemente sem delays)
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

    // 2. ATUALIZAÇÃO VISUAL (Executado apenas a cada 1 segundo)
    if (millis() - lastDisplayTime >= DISPLAY_INTERVAL) {
      lastDisplayTime = millis();

        // Read and Calculate
        float voltage = readVoltage();
        float ph = calculatePH(voltage);



        // Print to Serial
        Serial.print("Voltage: ");
        Serial.print(voltage, 3);
        Serial.print(" V | pH: ");
        Serial.println(ph, 2);

        // Render to OLED
        display.clearDisplay();

        // --- Top Section: Title ---
        display.setTextSize(1);
        display.setCursor(0, 0);
        display.print("Water pH:");

        // --- Middle Section: Giant pH Value ---
        display.setTextSize(3);
        display.setCursor(0, 20);
        display.print(ph, 2);

        // --- Bottom Section: Raw Voltage Info ---
        display.setTextSize(1);
        display.setCursor(0, 52);
        display.print("Raw: ");
        display.print(voltage, 3);
        display.print(" V");

        display.display();
    }
}
