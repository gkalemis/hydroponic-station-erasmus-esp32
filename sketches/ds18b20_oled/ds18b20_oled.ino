#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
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

// --- DS18B20 Sensor Configuration ---
// The GPIO pin connected to the yellow/data wire of the DS18B20.
#define DS18B20_PIN 10

// --- Component Instances ---
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);

// --- Non-Blocking Timer Settings ---
unsigned long lastDisplayTime = 0;
const unsigned long DISPLAY_INTERVAL = 1000; // Update frequency (1 second)

void setup() {
  // Initialize the Serial Monitor
  Serial.begin(115200);



    delay(1000);

    // 1. Initialize I2C Bus and OLED Display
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
    display.println("Init Water Temp...");
    display.display();
    delay(1500);

    // 2. Initialize the DS18B20 Sensor
    ds18b20.begin();

    Serial.println("--- Water Temperature Monitoring Active ---");
}

void loop() {
  // TIMED EXECUTION (Updates display and logs every 1 second)
  if (millis() - lastDisplayTime >= DISPLAY_INTERVAL) {
    lastDisplayTime = millis();

      // 1. Send the command to calculate temperature
      ds18b20.requestTemperatures();

      // 2. Fetch the calculated temperature in Celsius (Index 0 for single sensor)
      float waterTempC = ds18b20.getTempCByIndex(0);

      // 3. Prepare OLED Display
      display.clearDisplay();

    // 4. Hardware Error Handling
    if (waterTempC == DEVICE_DISCONNECTED_C) {
      Serial.println("[ERROR] DS18B20 disconnected! Check your wiring and the Pull-up resistor.");

        // Display error on OLED
        display.setTextSize(1);
        display.setCursor(0, 20);
        display.print("SENSOR ERROR");
        display.setCursor(0, 40);
        display.print("Check 4.7k Resistor");

      } else {
        // Print valid readings to Serial
        Serial.print("[STATUS] Water System -> Temp: ");
        Serial.print(waterTempC, 1);
        Serial.println(" C");

        // --- Top Section: Title ---
        display.setTextSize(1);
        display.setCursor(0, 0);



            display.print("Water Temp:");

            // --- Middle Section: Giant Temp Value ---
            display.setTextSize(3);
            display.setCursor(0, 20);
            display.print(waterTempC, 1);

            // --- Side Section: Unit Label ---
            display.setTextSize(1);
            display.setCursor(80, 20);
            display.print("C");
        }

        // 5. Push the rendered frame to the physical screen
        display.display();
    }
}
