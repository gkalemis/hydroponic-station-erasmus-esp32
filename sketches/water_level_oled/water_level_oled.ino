#include <Arduino.h>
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

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- Hardware Configuration ---
// The GPIO pin connected to the white wire of the float switch.
// The black wire must be connected to any GND pin.
#define WATER_LEVEL_PIN 2

// --- Non-Blocking Timer Settings ---
unsigned long lastDisplayTime = 0;
const unsigned long DISPLAY_INTERVAL = 1000; // Update frequency (1 second)

void setup() {
  // Initialize the Serial Monitor
  Serial.begin(115200);
  delay(1000);

    // 1. Initialize Sensor Pin
    // CRITICAL STEP: Enable the ESP32's internal pull-up resistor.
    pinMode(WATER_LEVEL_PIN, INPUT_PULLUP);

    // 2. Initialize I2C Bus and OLED Display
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

    Serial.println("--- Water Level Safety System Active ---");
}

void loop() {
  // TIMED EXECUTION (Updates display and logs every 1 second)
  if (millis() - lastDisplayTime >= DISPLAY_INTERVAL) {
    lastDisplayTime = millis();

      // 1. Read Sensor State
      int sensorState = digitalRead(WATER_LEVEL_PIN);

      // 2. Prepare OLED Display
      display.clearDisplay();

      // --- Top Section: Title ---



        display.setTextSize(1);
        display.setCursor(0, 0);
        display.print("Tank Reservoir:");

        // 3. Evaluate and Output
        if (sensorState == LOW) {
          // LOW (0): The float magnet closed the switch.
          Serial.println("[STATUS] Circuit CLOSED: Water level is OK.");

            // --- Middle Section: Safe ---
            // Text size 2 fits "LEVEL OK" perfectly within 128 pixels
            display.setTextSize(2);
            display.setCursor(0, 24);
            display.print("LEVEL OK");

            // --- Bottom Section: Subtext ---
            display.setTextSize(1);
            display.setCursor(0, 52);
            display.print("System Safe");

        } else {
          // HIGH (1): The float magnet moved away (OPEN circuit).
          Serial.println("[ALARM] Circuit OPEN: Water level is dangerously LOW!");

            // --- Middle Section: Alarm ---
            // "ALARM!" is short enough to use the giant text size 3
            display.setTextSize(3);
            display.setCursor(0, 20);
            display.print("ALARM!");

            // --- Bottom Section: Subtext ---
            display.setTextSize(1);
            display.setCursor(0, 52);
            display.print("WATER IS LOW");
        }

        // 4. Push the rendered frame to the physical screen
        display.display();
    }
}
