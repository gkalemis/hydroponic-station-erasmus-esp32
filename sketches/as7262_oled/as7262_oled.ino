#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Adafruit_AS726x.h"

// --- I2C Pins for ESP32-S3 (Shared Bus) ---
#define I2C_SDA 8
#define I2C_SCL 9

// --- OLED Display Configuration ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// --- Component Instances ---



Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_AS726x ams;

// --- Non-Blocking Timer Settings ---
unsigned long lastDisplayTime = 0;
const unsigned long DISPLAY_INTERVAL = 2000; // Update frequency (2 seconds)

void setup() {
  // Initialize the Serial Monitor
  Serial.begin(115200);
  delay(1000);

    // 1. Initialize I2C Bus on specific ESP32-S3 pins
    Wire.begin(I2C_SDA, I2C_SCL);

    // 2. Initialize OLED Display
    if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
      Serial.println(F("[ERROR] SSD1306 OLED allocation failed"));
      for(;;);
    }

    // Show Boot Screen
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 20);
    display.println("Init Spectral Sensor");
    display.display();
    delay(1500);

    // 3. Initialize AS7262 Sensor
    // We pass &Wire so the sensor knows to use our custom I2C pins
    if(!ams.begin(&Wire)) {
      Serial.println("[ERROR] AS7262 Sensor failed. Check I2C wiring!");

        // Display error on physical screen
        display.clearDisplay();
        display.setCursor(0, 20);
        display.print("SENSOR ERROR");
        display.setCursor(0, 40);
        display.print("Check AS7262 Wiring");
        display.display();
        for(;;); // Halt execution
    }

    Serial.println("--- Spectral Monitoring System Active ---");
}

void loop() {
  // TIMED EXECUTION (Updates display and logs every 2 seconds)
  if (millis() - lastDisplayTime >= DISPLAY_INTERVAL) {
    lastDisplayTime = millis();

        // 1. Trigger Measurement
        ams.startMeasurement();

        // 2. Wait for the sensor to finish measuring light levels
        bool isReady = false;
        while (!isReady) {



            delay(5);
            isReady = ams.dataReady();
        }

        // 3. Create the array and read Values from Sensor Memory
        uint16_t sensorValues[AS726x_NUM_CHANNELS];
        ams.readRawValues(sensorValues);

        // Extracting to variables for cleaner code below
        uint16_t violet = sensorValues[AS726x_VIOLET]; // 450nm
        uint16_t blue   = sensorValues[AS726x_BLUE];   // 500nm
        uint16_t green = sensorValues[AS726x_GREEN]; // 550nm
        uint16_t yellow = sensorValues[AS726x_YELLOW]; // 570nm
        uint16_t orange = sensorValues[AS726x_ORANGE]; // 600nm
        uint16_t red    = sensorValues[AS726x_RED];    // 650nm

        // 4. Output to Serial Monitor
        Serial.println("\n[STATUS] Spectral Data (Raw Units):");
        Serial.print("V: "); Serial.print(violet);
        Serial.print(" | B: "); Serial.print(blue);
        Serial.print(" | G: "); Serial.println(green);
        Serial.print("Y: "); Serial.print(yellow);
        Serial.print(" | O: "); Serial.print(orange);
        Serial.print(" | R: "); Serial.println(red);

        // 5. Update OLED Display (2-Column Layout)
        display.clearDisplay();

        // --- Top Section: Title ---
        display.setTextSize(1);
        display.setCursor(0, 0);
        display.print("Light Spectrum:");

        // --- Left Column ---
        display.setCursor(0, 20); display.print("V: "); display.print(violet);
        display.setCursor(0, 35); display.print("B: "); display.print(blue);
        display.setCursor(0, 50); display.print("G: "); display.print(green);

        // --- Right Column ---
        // Start drawing at pixel 64 (exactly halfway across the 128px screen)
        display.setCursor(64, 20); display.print("Y: "); display.print(yellow);
        display.setCursor(64, 35); display.print("O: "); display.print(orange);
        display.setCursor(64, 50); display.print("R: "); display.print(red);

        // 6. Push the rendered frame to the screen
        display.display();
    }
}
