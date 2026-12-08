#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// --- I2C Pins for ESP32-S3 (OLED) ---
#define I2C_SDA 8
#define I2C_SCL 9

// --- OLED Display Configuration ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// --- DHT22 Sensor Configuration ---
#define PIN_DHT 7       // GPIO pin connected to the sensor's data line
#define DHTTYPE DHT22   // Define the exact sensor model

// --- Component Instances ---
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DHT dht(PIN_DHT, DHTTYPE);

// --- Non-Blocking Timer Settings ---
unsigned long lastDisplayTime = 0;
const unsigned long DISPLAY_INTERVAL = 2000; // DHT22 requires at least 2000ms between reads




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
    display.println("Init Air Sensor...");
    display.display();
    delay(1500);

    // 2. Initialize DHT Sensor
    dht.begin();

    Serial.println("--- Air Monitoring System Active ---");
}

void loop() {
  // TIMED EXECUTION (Updates display and logs every 2 seconds)
  if (millis() - lastDisplayTime >= DISPLAY_INTERVAL) {
    lastDisplayTime = millis();

      // 1. Read Data
      // Read relative humidity (%) and temperature (Celsius)
      float humidity = dht.readHumidity();
      float temperature = dht.readTemperature();

    // 2. Hardware Error Handling
    if (isnan(humidity) || isnan(temperature)) {
       Serial.println("[ERROR] Failed to read from DHT sensor! Check Wiring (GPIO 7).");

        // Display error on OLED
        display.clearDisplay();
        display.setTextSize(1);
        display.setCursor(0, 20);
        display.print("SENSOR ERROR");
        display.setCursor(0, 40);
        display.print("Check Wiring (GPIO 7)");
        display.display();

      } else {
        // 3. Print valid readings to Serial
        Serial.print("[STATUS] Air Environment -> Temp: ");
        Serial.print(temperature, 1);
        Serial.print(" C | Humidity: ");
        Serial.print(humidity, 1);
        Serial.println(" %");




            // 4. Prepare OLED Display
            display.clearDisplay();

            // --- Top Section: Temperature ---
            display.setTextSize(1);
            display.setCursor(0, 0);
            display.print("Air Temp:");

            display.setTextSize(2);
            display.setCursor(0, 12);
            display.print(temperature, 1);

            display.setTextSize(1);
            display.setCursor(60, 12);
            display.print("C");

            // --- Bottom Section: Humidity ---
            display.setTextSize(1);
            display.setCursor(0, 32);
            display.print("Humidity:");

            display.setTextSize(2);
            display.setCursor(0, 44);
            display.print(humidity, 1);

            display.setTextSize(1);
            display.setCursor(60, 44);
            display.print("%");

            // 5. Push the rendered frame to the physical screen
            display.display();
        }
    }
}
