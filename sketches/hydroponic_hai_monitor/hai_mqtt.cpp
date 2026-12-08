#include "hai_mqtt.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <time.h>

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

namespace {
constexpr uint32_t PUBLISH_INTERVAL_MS = 60UL * 60UL * 1000UL;
constexpr uint32_t RETRY_INTERVAL_MS = 15000;
constexpr uint32_t MAX_SAMPLE_AGE_MS = 8000;
constexpr time_t MINIMUM_TLS_TIME = 1704067200;  // 2024-01-01 UTC

struct AirSample {
  float temperature;
  float humidity;
  uint32_t sampledAt;
};

QueueHandle_t airSamples = nullptr;

bool publishAirSample(PubSubClient& client, const AirSample& sample) {
  JsonDocument message;
  message["idStation"] = MQTT_STATION_ID;
  message["authToken"] = MQTT_STATION_TOKEN;
  JsonObject sensors = message["sensors"].to<JsonObject>();
  JsonObject air = sensors[MQTT_AIR_SENSOR_ID].to<JsonObject>();
  air["humidity"] = sample.humidity;
  air["temperature"] = sample.temperature;

  String payload;
  if (message.overflowed() || serializeJson(message, payload) != measureJson(message)) {
    return false;
  }
  return client.publish(MQTT_TOPIC, payload.c_str(), MQTT_RETAIN);
}

void runHaiMqtt(void*) {
  WiFiClientSecure connection;
  connection.setCACert(MQTT_ROOT_CA);
  connection.setHandshakeTimeout(5);
  PubSubClient client(connection);
  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setSocketTimeout(5);

  if (!client.setBufferSize(2048)) {
    Serial.println("HAI MQTT: buffer allocation failed.");
    vTaskSuspend(nullptr);
    return;
  }

  bool clockRequested = false;
  bool sent = false;
  uint32_t lastSent = 0;
  uint32_t lastAttempt = millis() - RETRY_INTERVAL_MS;

  for (;;) {
    const uint32_t now = millis();
    if (WiFi.status() != WL_CONNECTED) {
      if (client.connected()) client.disconnect();
      connection.stop();
      clockRequested = false;
    } else {
      if (!clockRequested) {
        configTime(0, 0, "pool.ntp.org", "time.cloudflare.com");
        clockRequested = true;
      }
      if (client.connected()) client.loop();

      const bool due = !sent || now - lastSent >= PUBLISH_INTERVAL_MS;
      AirSample sample{};
      if (due && now - lastAttempt >= RETRY_INTERVAL_MS && time(nullptr) >= MINIMUM_TLS_TIME &&
          xQueuePeek(airSamples, &sample, 0) == pdPASS &&
          millis() - sample.sampledAt < MAX_SAMPLE_AGE_MS &&
          isfinite(sample.temperature) && isfinite(sample.humidity)) {
        lastAttempt = now;
        if (!client.connected() && !client.connect(MQTT_STATION_ID, MQTT_USERNAME, MQTT_PASSWORD)) {
          Serial.printf("HAI MQTT: connection failed (state %d).\n", client.state());
        } else if (xQueuePeek(airSamples, &sample, 0) == pdPASS &&
                   millis() - sample.sampledAt < MAX_SAMPLE_AGE_MS &&
                   isfinite(sample.temperature) && isfinite(sample.humidity)) {
          if (publishAirSample(client, sample)) {
            sent = true;
            lastSent = millis();
            Serial.println("HAI MQTT: air readings sent.");
          } else {
            Serial.println("HAI MQTT: publish failed. Will retry.");
          }
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}
}  // namespace

void startHaiMqtt() {
  if (!HAI_MQTT_ENABLED) return;
  if (!MQTT_SERVER[0] || !MQTT_PORT || !MQTT_USERNAME[0] || !MQTT_PASSWORD[0] ||
      !MQTT_TOPIC[0] || !MQTT_STATION_ID[0] || !MQTT_STATION_TOKEN[0] ||
      !MQTT_AIR_SENSOR_ID[0] || !MQTT_ROOT_CA[0]) {
    Serial.println("HAI MQTT: complete the broker, station, sensor and TLS settings.");
    return;
  }

  airSamples = xQueueCreate(1, sizeof(AirSample));
  if (!airSamples || xTaskCreate(runHaiMqtt, "HAI MQTT", 8192, nullptr, 1, nullptr) != pdPASS) {
    if (airSamples) vQueueDelete(airSamples);
    airSamples = nullptr;
    Serial.println("HAI MQTT: could not start the background publisher.");
  }
}

void submitHaiAirSample(float temperature, float humidity, uint32_t sampledAt) {
  if (!airSamples) return;
  const AirSample sample{temperature, humidity, sampledAt};
  xQueueOverwrite(airSamples, &sample);
}
