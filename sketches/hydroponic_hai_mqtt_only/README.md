# HAI station with MQTT only

This standalone ESP32-S3 sketch adapts the final merged example from the **HAI Handbook, printed pages 28–30**. It sends air temperature and relative humidity to the HAI platform via MQTT. The sketch has no HTTP server, OLED output, or actuator control. It can be built independently of the LAN monitor sketches.

## Hardware and Arduino IDE

- The handbook example uses a **DHT11** with its data line on **GPIO 13**. For the station's **DHT22 on GPIO 7**, change `DHT_PIN` to `7` and `DHT_TYPE` to `DHT22` in the sketch. Wire the sensor with the appropriate pull-up for its module.
- Select **ESP32S3 Dev Module**. Install **DHT sensor library by Adafruit** and its dependencies, **PubSubClient** by Nick O'Leary, and **ArduinoJson 7** by Benoit Blanchon.
- Keep the entire folder together and open `hydroponic_hai_mqtt_only.ino` in Arduino IDE.

## Configure and verify

1. Copy `secrets.example.h` to `secrets.h` in this folder. Git ignores the local file. Fill in the Wi-Fi and MQTT credentials, broker host and port, topic, station ID and token from your own HAI configuration.
2. Set `MQTT_AIR_SENSOR_ID` to the registered air sensor ID. The expected HAI data fields are `temperature` and `humidity`. Set `MQTT_ROOT_CA` to the trusted CA certificate for your MQTT host as a C++ PEM string.
3. Set `HAI_MQTT_ENABLED` to `true`, verify the sketch, and upload it. The ESP32 needs outbound access to DNS, NTP and the MQTT TLS port.
4. Open Serial Monitor at 115200 baud. Check for `HAI MQTT: air readings sent.` and confirm that the measurements appear on the HAI platform. The client attempts the first send with a fresh valid sample after connecting, then publishes hourly. Retention is disabled by default.

Use one running sketch per HAI station ID to avoid conflicts between MQTT clients.
