#pragma once

// Copy this file to secrets.h, then enter your 2.4 GHz Wi-Fi details there.
constexpr char WIFI_SSID[] = "";
constexpr char WIFI_PASSWORD[] = "";

// Copy these values from your own HAI station's generated configuration.
constexpr bool HAI_MQTT_ENABLED = false;
constexpr char MQTT_SERVER[] = "";
constexpr unsigned int MQTT_PORT = 8883;
constexpr char MQTT_USERNAME[] = "";
constexpr char MQTT_PASSWORD[] = "";
constexpr char MQTT_TOPIC[] = "";
constexpr char MQTT_STATION_ID[] = "";
constexpr char MQTT_STATION_TOKEN[] = "";
constexpr char MQTT_AIR_SENSOR_ID[] = "";

// Paste the trusted CA certificate for your MQTT host as a PEM string.
constexpr char MQTT_ROOT_CA[] = "";
constexpr bool MQTT_RETAIN = false;
