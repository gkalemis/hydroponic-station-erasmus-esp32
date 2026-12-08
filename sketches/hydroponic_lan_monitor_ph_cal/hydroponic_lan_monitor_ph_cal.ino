#include <Arduino.h>
#include <EEPROM.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_AS726x.h>
#include <GravityTDS.h>
#include "ph_serial_calibration.h"
#include <DallasTemperature.h>
#include <OneWire.h>
#include <DHT.h>

#include "dashboard.h"
#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

constexpr int SDA_PIN = 8;
constexpr int SCL_PIN = 9;
constexpr int FLOAT_PIN = 2;
constexpr int DHT_PIN = 7;
constexpr int WATER_TEMP_PIN = 10;
constexpr int PUMP_PIN = 11;
constexpr int TDS_PIN = 4;
constexpr int PH_PIN = 5;
constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr uint8_t SPECTRAL_ADDRESS = 0x49;
constexpr uint32_t SAMPLE_MS = 2500;
constexpr uint32_t STALE_MS = 8000;
constexpr float TDS_FACTOR = 1.08f;
constexpr float FALLBACK_TEMP_C = 25.0f;

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_AS726x spectral;
DHT dht(DHT_PIN, DHT22);
OneWire oneWire(WATER_TEMP_PIN);
DallasTemperature waterProbe(&oneWire);
GravityTDS tdsSensor;
DFRobot_ESP_PH_WITH_ADC phSensor;
PhSerialCalibration phCalibration;
WebServer server(80);

struct Reading {
  float value = NAN;
  uint32_t updated = 0;
  bool attempted = false;

  void set(float sample, uint32_t now) {
    value = sample;
    updated = now;
    attempted = true;
  }

  const char* status(uint32_t now) const {
    if (!attempted) return "waiting";
    if (!isfinite(value)) return "unavailable";
    if (now - updated >= STALE_MS) return "stale";
    return "ok";
  }

  bool fresh(uint32_t now) const {
    return attempted && isfinite(value) && now - updated < STALE_MS;
  }
};

void appendReading(String& json, const char* key, const Reading& reading,
                   uint32_t now, uint8_t decimals);
void printReading(const char* label, const Reading& reading, uint32_t now);

Reading airTemp, humidity, waterTemp, level, tds, ec, ph, phMv, light[6];
bool oledReady = false;
bool waterPending = false;
bool spectralPending = false;
bool spectralReady = false;
bool analogUsesFallback = true;
float analogTemp = FALLBACK_TEMP_C;
uint32_t waterStarted = 0;
uint32_t spectralStarted = 0;
uint32_t lastSpectralPoll = 0;
uint32_t lastSample = 0;
uint32_t lastLevelSample = 0;
uint32_t lastOled = 0;
uint8_t oledPage = 0;
bool networkConfigured = false;
bool httpRunning = false;
IPAddress httpAddress;

bool i2cPresent(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

void sampleWaterTemperature(uint32_t now) {
  // Allow the full 12-bit conversion time even with a lower-resolution probe.
  if (!waterPending) {
    waterProbe.requestTemperatures();
    waterStarted = millis();
    waterPending = true;
  } else if (now - waterStarted >= 750) {
    const float value = waterProbe.getTempCByIndex(0);
    waterTemp.set(value == DEVICE_DISCONNECTED_C ? NAN : value, now);
    waterPending = false;
  }
}

void sampleSpectrum(uint32_t now) {
  if (!spectralPending || now - lastSpectralPoll < 50) return;
  lastSpectralPoll = now;
  const bool present = i2cPresent(SPECTRAL_ADDRESS);
  if (present && spectral.dataReady()) {
    uint16_t channels[AS726x_NUM_CHANNELS];
    spectral.readRawValues(channels);
    constexpr uint8_t channelIndexes[] = {
      AS726x_VIOLET, AS726x_BLUE, AS726x_GREEN,
      AS726x_YELLOW, AS726x_ORANGE, AS726x_RED
    };
    for (size_t i = 0; i < 6; ++i) light[i].set(channels[channelIndexes[i]], now);
  } else if (!present || now - spectralStarted >= 1000) {
    for (auto& channel : light) channel.set(NAN, now);
    spectralReady = false;
  } else {
    return;
  }
  spectralPending = false;
}

void sampleAirAndWaterQuality(uint32_t now) {
  if (now - lastSample < SAMPLE_MS) return;
  lastSample = now;
  airTemp.set(dht.readTemperature(), now);
  humidity.set(dht.readHumidity(), now);

  analogUsesFallback = !waterTemp.fresh(now);
  analogTemp = analogUsesFallback ? FALLBACK_TEMP_C : waterTemp.value;
  if (!phCalibration.active()) {
    const float ppm = tdsSensor.getTdsValue() * TDS_FACTOR;
    // Retain the POST diagnostic's near-zero check.
    tds.set(ppm > 0.1f ? ppm : NAN, now);
    ec.set(tds.value / 0.5f, now);
  }

  phMv.set(readPhMillivolts(PH_PIN), now);
  const float phValue = phMv.value >= 100.0f ? phSensor.readPH(phMv.value, analogTemp) : NAN;
  ph.set(phValue >= 0.0f && phValue <= 14.0f ? phValue : NAN, now);

  if (!spectralPending) {
    if (!i2cPresent(SPECTRAL_ADDRESS)) spectralReady = false;
    else if (!spectralReady) spectralReady = spectral.begin(&Wire);
    if (spectralReady) {
      spectral.startMeasurement();
      spectralStarted = lastSpectralPoll = millis();
      spectralPending = true;
    } else {
      for (auto& channel : light) channel.set(NAN, now);
    }
  }
}

void appendReading(String& json, const char* key, const Reading& reading,
                   uint32_t now, uint8_t decimals) {
  json += ",\"";
  json += key;
  json += "\":{\"value\":";
  if (reading.fresh(now)) json += String(reading.value, decimals);
  else json += "null";
  json += ",\"status\":\"";
  json += reading.status(now);
  json += "\"}";
}

void sendReadings() {
  const uint32_t now = millis();
  String json;
  json.reserve(1100);
  json = "{\"pumpCommand\":\"off\",\"compensation\":";
  if (phMv.attempted && now - phMv.updated < STALE_MS) {
    json += "{\"waterTempC\":";
    json += String(analogTemp, 2);
    json += ",\"fallback\":";
    json += (analogUsesFallback ? "true}" : "false}");
  } else {
    json += "null";
  }
  appendReading(json, "airTempC", airTemp, now, 1);
  appendReading(json, "humidityPct", humidity, now, 1);
  appendReading(json, "waterTempC", waterTemp, now, 2);
  appendReading(json, "waterLevelOk", level, now, 0);
  appendReading(json, "tdsPpm", tds, now, 1);
  appendReading(json, "ecUsCm", ec, now, 1);
  appendReading(json, "ph", ph, now, 2);
  appendReading(json, "phMv", phMv, now, 0);
  const char* channelKeys[] = {"violet", "blue", "green", "yellow", "orange", "red"};
  for (size_t i = 0; i < 6; ++i) appendReading(json, channelKeys[i], light[i], now, 0);
  json += '}';
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void serviceNetwork() {
  if (!networkConfigured) return;
  const bool connected = WiFi.status() == WL_CONNECTED;
  const IPAddress address = WiFi.localIP();
  if (httpRunning && (!connected || httpAddress != address)) {
    server.stop();
    httpRunning = false;
  }
  if (connected && !httpRunning && address != IPAddress(0, 0, 0, 0)) {
    httpAddress = address;
    server.begin();
    httpRunning = true;
    Serial.print("Dashboard: http://");
    Serial.println(httpAddress);
  }
  static uint32_t lastRetry = 0;
  const uint32_t now = millis();
  if (!connected && now - lastRetry >= 20000) {
    lastRetry = now;
    WiFi.reconnect();
  }
  if (httpRunning) server.handleClient();
}

void printReading(const char* label, const Reading& reading, uint32_t now) {
  display.print(label);
  if (reading.fresh(now)) display.println(reading.value, 1);
  else display.println("--");
}

void refreshOled(uint32_t now) {
  if (!oledReady || now - lastOled < 3000) return;
  lastOled = now;
  if (!i2cPresent(OLED_ADDRESS)) return;
  display.clearDisplay();
  display.setCursor(0, 0);
  if (httpRunning) display.println(httpAddress.toString());
  else display.println(networkConfigured ? "Wi-Fi offline" : "Wi-Fi not configured");

  if (oledPage == 0) {
    printReading("Air C: ", airTemp, now);
    printReading("Humidity %: ", humidity, now);
    printReading("Water C: ", waterTemp, now);
    display.print("Level: ");
    display.println(!level.fresh(now) ? "--" : level.value ? "OK" : "LOW / OPEN");
  } else {
    printReading("TDS ppm: ", tds, now);
    printReading("Est EC: ", ec, now);
    printReading("pH: ", ph, now);
    display.println(analogUsesFallback ? "Comp: fallback 25 C" : "Comp: water probe");
  }
  display.display();
  oledPage = 1 - oledPage;
}

void setup() {
  // The documented active-high relay is commanded off in monitor mode.
  digitalWrite(PUMP_PIN, LOW);
  pinMode(PUMP_PIN, OUTPUT);
  digitalWrite(PUMP_PIN, LOW);
  pinMode(FLOAT_PIN, INPUT_PULLUP);
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setTimeOut(25);
  oledReady = i2cPresent(OLED_ADDRESS) &&
              display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS, true, false);
  if (oledReady) {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
  }

  dht.begin();
  waterProbe.begin();
  waterProbe.setWaitForConversion(false);

  EEPROM.begin(64);
  analogReadResolution(12);
  analogSetPinAttenuation(TDS_PIN, ADC_11db);
  analogSetPinAttenuation(PH_PIN, ADC_11db);
  tdsSensor.setPin(TDS_PIN);
  tdsSensor.setAref(3.3f);
  tdsSensor.setAdcRange(4096.0f);
  tdsSensor.begin();
  phSensor.begin();
  Serial.println("pH calibration: ENTERPH, CALPH, EXITPH (Newline).");

  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", DASHBOARD_HTML); });
  server.on("/api/readings", HTTP_GET, sendReadings);
  networkConfigured = WIFI_SSID[0] != '\0';
  if (networkConfigured) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  } else {
    Serial.println("Set WIFI_SSID in secrets.h to enable the LAN dashboard.");
  }
  lastSample = millis();
}

void loop() {
  const uint32_t now = millis();
  sampleWaterTemperature(now);
  sampleSpectrum(now);
  if (now - lastLevelSample >= 250) {
    lastLevelSample = now;
    level.set(digitalRead(FLOAT_PIN) == LOW ? 1.0f : 0.0f, now);
  }
  const float compensation = waterTemp.fresh(now) ? waterTemp.value : FALLBACK_TEMP_C;
  phCalibration.poll(phSensor, PH_PIN, compensation);
  // GravityTDS implementations may also consume Serial input in update().
  if (!phCalibration.active() && !phCalibration.hasPendingInput() && Serial.available() == 0) {
    tdsSensor.setTemperature(compensation);
    tdsSensor.update();
  }
  sampleAirAndWaterQuality(now);
  refreshOled(now);
  serviceNetwork();
  delay(1);
}
