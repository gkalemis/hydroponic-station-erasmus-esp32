#include <Arduino.h>
#include <EEPROM.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <GravityTDS.h>

// --- I2C Pins for ESP32-S3 (OLED) ---
#define I2C_SDA 8
#define I2C_SCL 9

// --- OLED Display Configuration ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- TDS Sensor Configuration ---
#define TDS_PIN 4

// --- Global Variables ---
GravityTDS gravityTds;
const float calibrationFactor = 1.20;
float currentTemperature = 18.3;

// --- Non-Blocking Timer Settings ---
unsigned long lastDisplayTime = 0;
const unsigned long DISPLAY_INTERVAL = 1000;



void setup() {
  // Initialize the Serial Monitor
  Serial.begin(115200);
  delay(1000);

    // 1. ESP32 Specific Setup (EEPROM & ADC)
    // Initialize EEPROM so the library retrieves calibration data.
    EEPROM.begin(64);
    analogReadResolution(12);
    analogSetPinAttenuation(TDS_PIN, ADC_11db);

    // 2. Initialize I2C Bus and OLED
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
    display.println("System Booting...");
    display.display();
    delay(1500);

    // 3. Initialize Gravity TDS Library
    gravityTds.setPin(TDS_PIN);
    gravityTds.setAref(3.3f);
    gravityTds.setAdcRange(4096.0f); // 12-bit ADC range specific to the ESP32-S3
    gravityTds.begin();

    Serial.println("--- Water TDS Monitoring System Active ---");
}

void loop() {
  // 1. CONSTANT EXECUTION
  // The library runs continuously in the background to take multiple samples for stability.
  gravityTds.setTemperature(currentTemperature);
  gravityTds.update();

    // 2. TIMED EXECUTION (Updates display and logs every 1 second)
    if (millis() - lastDisplayTime >= DISPLAY_INTERVAL) {
      lastDisplayTime = millis();

      float baseTds = gravityTds.getTdsValue();
      float tdsFinal = baseTds * calibrationFactor;
      float microsiemens = tdsFinal / 0.5;

      // Output to Serial Monitor
      Serial.print("Temp: ");
      Serial.print(currentTemperature, 1);
      Serial.print(" C | TDS: ");
      Serial.print(tdsFinal, 0);
      Serial.print(" ppm | EC: ");
      Serial.print(microsiemens, 0);



        Serial.println(" uS/cm");

        // Output to OLED Display
        display.clearDisplay();

        // --- Top Bar: Temperature ---
        display.setTextSize(1);
        display.setCursor(0, 0);
        display.print("Water Temp: ");
        display.print(currentTemperature, 1);
        display.print(" C");

        // --- Middle Section: Giant TDS Value ---
        display.setTextSize(3);
        display.setCursor(0, 16);
        display.print(tdsFinal, 0);

        // Small "ppm" label
        display.setTextSize(1);
        display.setCursor(80, 32);
        display.print("ppm");

        // --- Bottom Section: EC Value ---
        display.setTextSize(1);
        display.setCursor(0, 50);
        display.print("EC: ");
        display.print(microsiemens, 0);
        display.print(" uS/cm");

        display.display();
    }
}
