#include <Arduino.h>
#include <EEPROM.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <GravityTDS.h>
#include <DFRobot_ESP_PH_WITH_ADC.h>
#include <DallasTemperature.h>
#include <OneWire.h>
#include <DHT.h>
#include "Adafruit_AS726x.h"

// ==========================================
// 1. PIN MAPPING & HARDWARE DEFINITIONS
// ==========================================
#define I2C_SDA 8
#define I2C_SCL 9
#define WATER_LEVEL_PIN 2
#define DHT_PIN 7
#define DS18B20_PIN 10
#define PUMP_PIN 11




// Analog Sensors (Must be on different ADC pins)
#define TDS_PIN 4
#define PH_PIN 5

// --- Component Instances ---
Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_AS726x ams;
DHT dht(DHT_PIN, DHT22);
OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);
GravityTDS gravityTds;
DFRobot_ESP_PH_WITH_ADC phSensor;

// --- Global Diagnostic Variables ---
float diagnosticWaterTemp = 25.0; // Fallback for TDS/pH compensation

// ==========================================
// 2. MODULAR DIAGNOSTIC FUNCTIONS
// ==========================================

void initSystemCore() {
  Serial.begin(115200);
  delay(1500);

    EEPROM.begin(64);
    analogReadResolution(12);

    analogSetPinAttenuation(TDS_PIN, ADC_11db);
    analogSetPinAttenuation(PH_PIN, ADC_11db);

    Serial.println("\n======================================");
    Serial.println("   HYDRO-SYSTEM POST DIAGNOSTIC");
    Serial.println("======================================\n");
}

void checkOLED() {
  // Initialize the I2C bus for all connected devices (OLED and AS7262)
  Wire.begin(I2C_SDA, I2C_SCL);

    if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
      Serial.println("[ERROR] OLED Display not found on I2C bus!");
    } else {
      Serial.println("[ OK ] OLED Display: Initialized.");
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 0);
      display.println("SYSTEM POST CHECK...");
      display.display();
    }
}

void checkSpectralLight() {
  // Utilizes the Wire bus already opened by checkOLED()
  if (!ams.begin(&Wire)) {
    Serial.println("[ERROR] AS7262 Sensor: Not found on I2C bus! Check wiring.");
  } else {
    Serial.print("[ OK ] AS7262 Sensor: Initialized. Taking test reading... ");




        // Trigger a quick reading for diagnostic purposes
        ams.startMeasurement();
        bool isReady = false;
        while (!isReady) {
          delay(5);
          isReady = ams.dataReady();
        }

        uint16_t sensorValues[AS726x_NUM_CHANNELS];
        ams.readRawValues(sensorValues);

        Serial.println("Done.");
        Serial.print("       -> Sample (R/G/B): ");
        Serial.print(sensorValues[AS726x_RED]); Serial.print(" / ");
        Serial.print(sensorValues[AS726x_GREEN]); Serial.print(" / ");
        Serial.println(sensorValues[AS726x_BLUE]);
    }
}

void checkWaterLevel() {
  pinMode(WATER_LEVEL_PIN, INPUT_PULLUP);
  int floatState = digitalRead(WATER_LEVEL_PIN);
  Serial.print("[ OK ] Water Level: ");
  Serial.println(floatState == LOW ? "SAFE (Closed)" : "ALARM (Open)");
}

void checkWaterTemp() {
  ds18b20.begin();
  ds18b20.requestTemperatures();
  float waterTemp = ds18b20.getTempCByIndex(0);

    if (waterTemp == DEVICE_DISCONNECTED_C) {
      Serial.println("[ERROR] DS18B20 Water Temp: Disconnected!");
    } else {
      diagnosticWaterTemp = waterTemp;
      Serial.print("[ OK ] DS18B20 Water Temp: ");
      Serial.print(waterTemp, 1);
      Serial.println(" C");
    }
}

void checkAirEnvironment() {
  dht.begin();
  delay(2000); // DHT22 requires 2 seconds to warm up
  float airTemp = dht.readTemperature();
  float airHum = dht.readHumidity();

    if (isnan(airTemp) || isnan(airHum)) {
      Serial.println("[ERROR] DHT22 Air Sensor: Read error / Disconnected!");
    } else {
      Serial.print("[ OK ] DHT22 Air Env: ");
      Serial.print(airTemp, 1); Serial.print(" C | Hum: ");
      Serial.print(airHum, 1); Serial.println(" %");
    }
}

void checkTDS() {
  const float calibrationFactor = 1.20;




    gravityTds.setPin(TDS_PIN);
    gravityTds.setAref(3.3f);
    gravityTds.setAdcRange(4096.0f);
    gravityTds.begin();

    gravityTds.setTemperature(diagnosticWaterTemp);
    gravityTds.update();

    float tdsValue = gravityTds.getTdsValue() * calibrationFactor;

    if (tdsValue <= 0.1) {
      Serial.println("[ERROR] TDS Sensor: Disconnected or reading 0!");
    } else {
      Serial.print("[ OK ] TDS Sensor: ");
      Serial.print(tdsValue, 0);
      Serial.println(" ppm");
    }
}

void checkPH() {
  phSensor.begin();

    long phSumMv = 0;
    for(int i = 0; i < 10; i++) {
      phSumMv += analogReadMilliVolts(PH_PIN);
      delay(2);
    }

    float voltageMv = phSumMv / 10.0;
    float phValue = phSensor.readPH(voltageMv, diagnosticWaterTemp);

    if (voltageMv < 100.0) {
      Serial.println("[ERROR] pH Sensor: Disconnected or no power!");
    } else {
      Serial.print("[ OK ] pH Sensor: ");
      Serial.print(phValue, 2);
      Serial.println(" pH");
    }
}

void checkPumpRelay() {
  pinMode(PUMP_PIN, OUTPUT);

    Serial.println("[ OK ] Pump Relay: Testing physical ON state (2 seconds)...");
    digitalWrite(PUMP_PIN, HIGH);
    delay(2000);

    digitalWrite(PUMP_PIN, LOW);
    Serial.println("[ OK ] Pump Relay: Test complete. Set to SAFE (OFF).");
}

void finishDiagnostic() {
  Serial.println("\n======================================");
  Serial.println("   DIAGNOSTIC COMPLETE. HALTING.");
  Serial.println("======================================\n");

    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 20);



    display.println("DIAGNOSTIC COMPLETE");
    display.setCursor(0, 40);
    display.println("Check Serial Monitor");
    display.display();
}

// ==========================================
// 3. MAIN EXECUTION (Clean Architecture)
// ==========================================
void setup() {
  initSystemCore();

    // I2C bus is initialized in checkOLED and shared with AS7262
    checkOLED();
    checkSpectralLight();

    // Digital Sensors
    checkWaterLevel();
    checkWaterTemp();
    checkAirEnvironment();

    // Analog Water Quality Sensors
    checkTDS();
    checkPH();

    delay(2000);

    // Actuators
    checkPumpRelay();

    finishDiagnostic();
}

void loop() {
  // The system halts here by design.
}
