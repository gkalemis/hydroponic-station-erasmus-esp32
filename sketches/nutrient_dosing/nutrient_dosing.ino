#include <Arduino.h>
#include <EEPROM.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <GravityTDS.h>
#include <DallasTemperature.h>
#include <OneWire.h>

// --- I2C Pins for ESP32-S3 (OLED) ---
#define I2C_SDA 8
#define I2C_SCL 9

// --- OLED Display Configuration ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// --- Pin Definitions ---
#define TDS_PIN 4        // Analog pin for TDS Sensor
#define DS18B20_PIN 10   // Digital pin for Water Temp
#define PUMP_PIN 11      // Digital pin for Pump Relay

// --- Relay Logic (Active-Low) ---
#define PUMP_ON HIGH
#define PUMP_OFF LOW

// --- Component Instances ---
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);
GravityTDS gravityTds;

// --- Global Variables & Calibration ---
const float calibrationFactor = 1.20;
float currentWaterTempC = 25.0;
float currentTdsFinal = 0.0;
float currentEC = 0.0;

// --- Dosing State Machine Settings ---
const float TDS_MIN_THRESHOLD = 500.0;      // Trigger threshold in ppm
unsigned long pumpTimer = 0;
bool isDosing = false;
bool isCooldown = false;

const unsigned long DOSE_TIME = 2000;      // 2 seconds of active pumping
const unsigned long COOLDOWN_TIME = 10000; // 10 seconds of stabilization/mixing time

// --- Non-Blocking Timer Settings ---
unsigned long lastDisplayTime = 0;
const unsigned long DISPLAY_INTERVAL = 1000; // Update display every 1 second

void setup() {
  // Initialize the Serial Monitor
  Serial.begin(115200);


    delay(1000);

    // 1. Initialize Pump Relay (Safety: force OFF on boot)
    pinMode(PUMP_PIN, OUTPUT);
    digitalWrite(PUMP_PIN, PUMP_OFF);

    // 2. Initialize DS18B20 Temp Sensor
    ds18b20.begin();

    // 3. Initialize ESP32 ADC & EEPROM for GravityTDS
    EEPROM.begin(64);
    analogReadResolution(12);
    analogSetPinAttenuation(TDS_PIN, ADC_11db);

    gravityTds.setPin(TDS_PIN);
    gravityTds.setAref(3.3f);
    gravityTds.setAdcRange(4096.0f);
    gravityTds.begin();

    // 4. Initialize I2C Bus and OLED Display
    Wire.begin(I2C_SDA, I2C_SCL);
    if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
      Serial.println(F("[ERROR] SSD1306 allocation failed"));
      for(;;);
    }

    // Show Boot Screen
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 20);
    display.println("System Booting...");
    display.display();
    delay(1500);

    Serial.println("--- Smart Hydroponic Pulse Controller Active ---");
}

void loop() {
  unsigned long currentMillis = millis();

    // --- 1. CONTINUOUS SENSOR POLLING ---
    // Read sensors constantly to keep values up to date
    ds18b20.requestTemperatures();
    float tempReading = ds18b20.getTempCByIndex(0);

    if (tempReading != DEVICE_DISCONNECTED_C) {
      currentWaterTempC = tempReading;
    }

    gravityTds.setTemperature(currentWaterTempC);
    gravityTds.update();

    // Calculate final TDS and EC
    currentTdsFinal = gravityTds.getTdsValue() * calibrationFactor;
    currentEC = currentTdsFinal / 0.5;


    // --- 2. NON-BLOCKING AUTOMATION LOGIC ---


  // Warm-up Shield: Ignore pump triggers during the first 5 seconds of boot
  if (currentMillis < 5000) {
    // Let the sensors stabilize their raw electrical signals first
  }
  else if (isDosing) {
    // Check if the 2-second dosing pulse is completed
    if (currentMillis - pumpTimer >= DOSE_TIME) {
      digitalWrite(PUMP_PIN, PUMP_OFF); // Shut off the pump
      isDosing = false;
      isCooldown = true;                // Move directly to stabilization state
      pumpTimer = currentMillis;        // Reset timer for the cooldown phase
      Serial.println("[PUMP] Pulse complete. Disabling and waiting 10s for water to mix.");
    }
  }
  else if (isCooldown) {
    // Check if the 10-second mixing/stabilization period is completed
    if (currentMillis - pumpTimer >= COOLDOWN_TIME) {
      isCooldown = false; // Cooldown finished, logic is unlocked for evaluation again
      Serial.println("[PUMP] Water stabilized. Ready for next evaluation.");
    }
  }
  else {
    // System is IDLE. Evaluate if nutrients are needed
    // Safety check: Ensure reading is above 10 ppm to avoid triggering on a disconnected sensor
    if (currentTdsFinal < TDS_MIN_THRESHOLD && currentTdsFinal > 10.0) {
      digitalWrite(PUMP_PIN, PUMP_ON); // Turn on the pump
      isDosing = true;
      pumpTimer = currentMillis;       // Record the exact timestamp of activation
      Serial.println("[PUMP] TDS low! Dispensing nutrients for 2 seconds...");
    }
  }


  // --- 3. DISPLAY & LOGGING FREQUENCY (Every 1 Second) ---
  if (currentMillis - lastDisplayTime >= DISPLAY_INTERVAL) {
    lastDisplayTime = currentMillis;

      // Serial Debug output
      Serial.print("[STATUS] Temp: ");
      Serial.print(currentWaterTempC, 1);
      Serial.print(" C | TDS: ");
      Serial.print(currentTdsFinal, 0);
      Serial.print(" ppm | EC: ");
      Serial.print(currentEC, 0);
      Serial.print(" uS/cm | State: ");

      if (isDosing) Serial.println("DOSING (2s)");
      else if (isCooldown) Serial.println("STABILIZING (10s)");
      else Serial.println("MONITORING");

      // OLED Graphic Update
      display.clearDisplay();

      // Line 1: Water Temperature
      display.setTextSize(1);


        display.setCursor(0, 0);
        display.print("Water Temp: ");
        display.print(currentWaterTempC, 1);
        display.print(" C");

        // Line 2: Main TDS Reading
        display.setTextSize(3);
        display.setCursor(0, 16);
        display.print(currentTdsFinal, 0);

        display.setTextSize(1);
        display.setCursor(85, 32);
        display.print("ppm");

        // Line 3: System Dynamic Status Bar
        display.setTextSize(1);
        display.setCursor(0, 52);
        display.print("Status: ");

        if (isDosing) {
          display.print("PUMPING...");
        } else if (isCooldown) {
          display.print("STABILIZING");
        } else {
          display.print("SAFE");
        }

        display.display();
    }
}
