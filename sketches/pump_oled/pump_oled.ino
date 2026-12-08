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
// The GPIO pin connected to the relay controlling the peristaltic pump
#define PUMP_PIN 11

// --- Relay Logic (Active-High) ---
// This specific relay module activates the circuit when the signal is HIGH
#define PUMP_ON HIGH
#define PUMP_OFF LOW

// --- Non-Blocking State Machine Settings ---
unsigned long previousStateTime = 0;
const unsigned long ON_DURATION = 3000; // Run motor for 3 seconds
const unsigned long OFF_DURATION = 5000; // Wait 5 seconds between cycles

// Tracks the current physical state of the pump
bool isPumpRunning = false;

// Helper function to draw the OLED frame based on the pump state
void updateDisplay() {
  display.clearDisplay();

    // --- Top Section: Title ---
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print("Peristaltic Pump:");

    if (isPumpRunning) {
      // Motor is actively pumping
      display.setTextSize(3);
      display.setCursor(0, 25);
      display.print("ON >>>");

      display.setTextSize(1);
      display.setCursor(0, 55);
      display.print("Dosing Nutrients...");
    } else {
      // Motor is resting
      display.setTextSize(3);
      display.setCursor(0, 25);
      display.print("OFF |||");

        display.setTextSize(1);
        display.setCursor(0, 55);
        display.print("Standby Mode");
    }

    // Push the rendered frame to the physical screen
    display.display();
}

void setup() {
  Serial.begin(115200);
  delay(1000);

    // 1. Configure the relay pin as an output
    pinMode(PUMP_PIN, OUTPUT);




    // SAFETY FIRST:
    // Immediately write LOW to ensure the pump is OFF when the ESP32 boots up.
    // Without this, the relay might briefly trigger during the boot process.
    digitalWrite(PUMP_PIN, PUMP_OFF);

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
    display.println("Init Pump Relay...");
    display.display();
    delay(1500);

    Serial.println("--- Peristaltic Pump System Active ---");

    // Initialize the first state visually
    updateDisplay();
}

void loop() {
  // Capture the current elapsed time
  unsigned long currentMillis = millis();

    // Evaluate the state machine
    if (isPumpRunning) {
      // If the pump is currently ON, check if the 3-second duration has passed
      if (currentMillis - previousStateTime >= ON_DURATION) {
        previousStateTime = currentMillis; // Reset timer
        isPumpRunning = false;              // Update logical state

            Serial.println("[STATUS] Motor OFF ||| (Waiting 5 seconds...)");
            digitalWrite(PUMP_PIN, PUMP_OFF);   // Execute physical hardware change
            updateDisplay();                    // Refresh OLED visually
      }
    } else {
      // If the pump is currently OFF, check if the 5-second rest duration has passed
      if (currentMillis - previousStateTime >= OFF_DURATION) {
        previousStateTime = currentMillis; // Reset timer
        isPumpRunning = true;               // Update logical state

            Serial.println("[STATUS] Motor ON   >>> (Pumping for 3 seconds...)");
            digitalWrite(PUMP_PIN, PUMP_ON);     // Execute physical hardware change
            updateDisplay();                     // Refresh OLED visually
        }
    }
}
