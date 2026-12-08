#include <Arduino.h>
#include <DHT.h>
#include <WiFi.h>

#include "hai_mqtt.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

// Hardware from the HAI handbook's final DHT11 example.
constexpr int DHT_PIN = 13;
constexpr int DHT_TYPE = DHT11;
constexpr uint32_t SAMPLE_INTERVAL_MS = 2500;
constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 20000;

DHT dht(DHT_PIN, DHT_TYPE);
bool wifiConfigured = false;
uint32_t lastSample = 0;
uint32_t lastWifiRetry = 0;

void setup() {
  Serial.begin(115200);
  dht.begin();
  lastSample = millis();

  wifiConfigured = WIFI_SSID[0] != '\0';
  if (!wifiConfigured) {
    Serial.println("Set WIFI_SSID in secrets.h to connect the HAI station.");
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWifiRetry = millis();
  startHaiMqtt();
}

void loop() {
  const uint32_t now = millis();
  if (wifiConfigured && WiFi.status() != WL_CONNECTED &&
      now - lastWifiRetry >= WIFI_RETRY_INTERVAL_MS) {
    lastWifiRetry = now;
    WiFi.reconnect();
  }
  if (now - lastSample >= SAMPLE_INTERVAL_MS) {
    lastSample = now;
    const float temperature = dht.readTemperature();
    const float humidity = dht.readHumidity();
    submitHaiAirSample(temperature, humidity, millis());
  }
  delay(10);
}
