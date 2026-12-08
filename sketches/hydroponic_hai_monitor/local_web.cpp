#include <WebServer.h>

#include "dashboard.h"
#include "local_web.h"
#include "readings.h"

namespace {
WebServer server(80);

static void appendReading(String& json, const char* key, const Reading& reading,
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

static void sendReadings() {
  const uint32_t now = millis();
  String json;
  json.reserve(1100);
  json = "{\"pumpCommand\":\"off\",\"compensation\":";
  if (phMv.attempted && now - phMv.updated < Reading::STALE_MS) {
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

}  // namespace

void configureLocalWeb() {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", DASHBOARD_HTML); });
  server.on("/api/readings", HTTP_GET, sendReadings);
}

void startLocalWeb() { server.begin(); }
void stopLocalWeb() { server.stop(); }
void serviceLocalWeb() { server.handleClient(); }
