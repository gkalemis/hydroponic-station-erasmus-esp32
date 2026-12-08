# hydroponic_hai_monitor_ph_cal

Open `hydroponic_hai_monitor_ph_cal.ino`. Follow the [pH calibration guide](../../PH_CALIBRATION.md).


Open `hydroponic_hai_monitor_ph_cal.ino` in Arduino IDE with the entire folder present. This sketch uses the ESP32-S3 wiring and sensor libraries from the [LAN monitor](../hydroponic_lan_monitor/), including the **DHT22 on GPIO 7**. The DHT11 on GPIO 13 in the HAI handbook is the hardware for its example station. Install **PubSubClient** by Nick O'Leary and **ArduinoJson 7** by Benoit Blanchon in addition to the LAN monitor dependencies.

## Connect to Wi-Fi and open the dashboard

1. Copy `secrets.example.h` to `secrets.h` in this folder and enter the Wi-Fi details. Git ignores the local file.
2. Select **ESP32S3 Dev Module** in Arduino IDE, verify and upload. Open Serial Monitor at 115200 baud.
3. Open `http://<ESP32-IP>/` from the same LAN. The IP appears in the Serial Monitor and on the OLED. The web server is in `local_web.cpp` and serves all readings at `/` and `/api/readings`. The relay output is commanded off in monitor mode.

## Enable HAI MQTT

1. Generate the code for your station in the HAI platform. In `secrets.h`, copy that station's MQTT host, port, topic, MQTT login, station ID and station token. Copy the registered air sensor's ID into `MQTT_AIR_SENSOR_ID`. That sensor must have the fields `humidity` and `temperature` with the same spelling as in the generated code. Use your own station values.
2. Paste the trusted CA certificate for your MQTT host into `MQTT_ROOT_CA` as a PEM string. For example, use a C++ raw string with `R"PEM(`, the full certificate text and `)PEM"`. The TLS connection needs a valid device clock, which the sketch synchronizes using NTP.
3. Set `HAI_MQTT_ENABLED` to `true`, recompile and upload. Allow outbound DNS, NTP and the MQTT TLS port from the ESP32. Keep the HTTP dashboard on the LAN.
4. Watch for `HAI MQTT: air readings sent.` at 115200 baud and verify that the measurement appears on the HAI platform. That serial message confirms the client wrote the publish packet. Check the platform to confirm ingestion.

The publisher uses the JSON structure from the final merged example in **HAI Handbook, printed pages 28–30**. It sends `idStation`, `authToken` and `sensors[<air sensor ID>]` with `humidity` and `temperature`. It attempts the first send with a fresh valid sample after connecting, then sends hourly. Water temperature and level, TDS, estimated EC, pH and spectrum are available locally. Publishing those readings to HAI requires their registered sensor IDs and field mappings.

MQTT runs in a separate task, so broker retries do not run inside the dashboard loop. The defaults leave cloud publishing disabled and MQTT retention off. If the HAI operator requires retained messages, set `MQTT_RETAIN` only after confirming the topic's access policy, because the payload contains the station token.
