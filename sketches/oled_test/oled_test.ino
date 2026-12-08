#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>


// --- I2C Pins for ESP32-S3 ---
#define I2C_SDA 8
#define I2C_SCL 9


// --- OLED Display Configuration ---
#define SCREEN_WIDTH 128            // OLED display width, in pixels
#define SCREEN_HEIGHT 64            // OLED display height, in pixels
#define OLED_RESET -1               // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C // The standard I2C address for 0.96" OLEDs


// Instantiate the display object
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);


void setup() {
  // Initialize the Serial Monitor for debugging
  Serial.begin(115200);


        delay(1000);


    // 1. Initialize I2C Bus with custom pins (SDA=8, SCL=9)
    Wire.begin(I2C_SDA, I2C_SCL);


    // 2. Initialize OLED Display
    // SSD1306_SWITCHCAPVCC generates display voltage from the 3.3V internally
    if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
         Serial.println(F("[ERROR] SSD1306 OLED allocation failed. Check wiring."));
         for(;;); // Don't proceed, loop forever
    }


    Serial.println("[INFO] OLED Display Initialized Successfully.");


    // 3. Clear the internal buffer
    display.clearDisplay();


    // 4. Set text properties
    display.setTextSize(1);                  // Normal 1:1 pixel scale
    display.setTextColor(SSD1306_WHITE);     // Draw white text
    display.setCursor(0, 10);               // Start at X=0, Y=10


    // 5. Print the message to the internal buffer
    display.println("OLED Display");
    display.println("Status: Online");
    display.println("Pins: SDA=8 | SCL=9");


    // 6. Push the buffer to the physical screen
    display.display();
}


void loop() {
    // For a simple hardware validation test, the loop can remain empty.
    // The screen will continuously display the text rendered in setup().
}
