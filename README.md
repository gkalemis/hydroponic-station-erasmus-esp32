# Hydroponic Station Arduino Sketches

ESP32-S3 sketches from *Hydroponics, AI, and IoT for Sustainable Education*, IoT Hydroponic Kit and AI Platform handbook, project 2024-1-PT01-KA220-SCH-000248303. This package contains one folder for each of the 17 handbook listings, two uploaded calibration variants, a continuous LAN monitor, and a combined HAI MQTT and LAN monitor.

## Set up Arduino IDE

1. Install **esp32 by Espressif Systems** in Boards Manager. The handbook gives [this package index](https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json) for **Additional Boards Manager URLs**.
2. Select **ESP32S3 Dev Module** for the handbook hardware and select its USB port. Enable **USB CDC On Boot** if using the ESP32-S3 native USB connection for Serial Monitor.
3. Install the libraries listed for the sketch you want to run. The ESP32 board package supplies Arduino.h, Wire, EEPROM and Preferences. The handbook points to [MarkJB/TDS_Sensor](https://github.com/MarkJB/TDS_Sensor) for GravityTDS. For POST, use a library that provides the exact header `DFRobot_ESP_PH_WITH_ADC.h`.
4. Wire the selected components with power disconnected. Use a common ground for the ESP32 and its signal-side modules. The OLED examples use a 128 × 64 SSD1306 at address `0x3C` on GPIO 8 (SDA) and GPIO 9 (SCL).
5. Open one `.ino` at a time from its matching folder. Click **Verify**, then **Upload**. Open **Serial Monitor at 115200 baud**. For startup messages, open the monitor and reset the board.

## Sketches

| Sketch | Handbook § | Extra libraries | Wiring and first check |
| --- | --- | --- | --- |
| [oled_test](sketches/oled_test/oled_test.ino) | 8.1.3 | Adafruit GFX + Adafruit SSD1306 | Connect the OLED to SDA GPIO 8 and SCL GPIO 9. Expect `Status: Online` on the display. |
| [dht22_serial](sketches/dht22_serial/dht22_serial.ino) | 8.2.3 | DHT sensor library by Adafruit | Connect DHT22 DATA to GPIO 7. Expect temperature and relative humidity about every two seconds. |
| [dht22_oled](sketches/dht22_oled/dht22_oled.ino) | 8.2.3 | DHT sensor library by Adafruit + Adafruit GFX + Adafruit SSD1306 | Connect DHT22 DATA to GPIO 7 and add the OLED. Compare temperature and humidity shown on both outputs. |
| [ph_serial_reconstructed](sketches/ph_serial_reconstructed/ph_serial_reconstructed.ino) | 8.3.3 | None | Connect the analog pH signal to GPIO 1. Follow the calibration steps below. See the preserved fragment and reconstruction notes. |
| [ph_oled](sketches/ph_oled/ph_oled.ino) | 8.3.3 | Adafruit GFX + Adafruit SSD1306 | Connect the pH module analog output to GPIO 1. Add the OLED, then follow the two-buffer calibration below. |
| [tds_serial](sketches/tds_serial/tds_serial.ino) | 8.4.3 | GravityTDS | Connect the TDS module analog output to GPIO 4. Set `currentTemperature` and validate `calibrationFactor` against your reference before interpreting ppm or estimated EC. |
| [tds_oled](sketches/tds_oled/tds_oled.ino) | 8.4.3 | GravityTDS + Adafruit GFX + Adafruit SSD1306 | Connect the TDS analog output to GPIO 4 and add the OLED. Verify temperature compensation and calibration against your reference. |
| [water_level_serial](sketches/water_level_serial/water_level_serial.ino) | 8.5.3 | None | Connect the float switch between GPIO 2 and GND. Move the float to verify closed = OK and open = low-level alarm. |
| [water_level_oled](sketches/water_level_oled/water_level_oled.ino) | 8.5.3 | Adafruit GFX + Adafruit SSD1306 | Connect the float switch between GPIO 2 and GND and add the OLED. Move the float and check both OLED states. |
| [ds18b20_serial](sketches/ds18b20_serial/ds18b20_serial.ino) | 8.6.3 | OneWire + DallasTemperature | Connect DATA to GPIO 10, with a 4.7 kΩ pull-up to 3.3 V. Expect water temperature in °C. |
| [ds18b20_oled](sketches/ds18b20_oled/ds18b20_oled.ino) | 8.6.3 | OneWire + DallasTemperature + Adafruit GFX + Adafruit SSD1306 | Connect DATA to GPIO 10, with a 4.7 kΩ pull-up to 3.3 V, and add the OLED. Check that the display agrees with the serial output. |
| [as7262_serial](sketches/as7262_serial/as7262_serial.ino) | 8.7.3 | Adafruit AS726x | Connect the AS7262 to SDA GPIO 8 and SCL GPIO 9. Vary the lighting and watch the six raw spectral channels. |
| [as7262_oled](sketches/as7262_oled/as7262_oled.ino) | 8.7.3 | Adafruit AS726x + Adafruit GFX + Adafruit SSD1306 | Connect the AS7262 and OLED to the shared I²C bus. Verify the six channels respond to changing light. |
| [pump_serial](sketches/pump_serial/pump_serial.ino) | 8.8.3 | None | Connect the relay control input to GPIO 11. With the pump disconnected, verify the relay cycles 3 seconds ON and 5 seconds OFF. The code drives HIGH for ON and LOW for OFF. |
| [pump_oled](sketches/pump_oled/pump_oled.ino) | 8.8.3 | Adafruit GFX + Adafruit SSD1306 | Connect the relay control input to GPIO 11 and add the OLED. With the pump disconnected, verify the 3-second ON and 5-second OFF cycle against the displayed state. |
| [nutrient_dosing](sketches/nutrient_dosing/nutrient_dosing.ino) | 8.9 | GravityTDS + OneWire + DallasTemperature + Adafruit GFX + Adafruit SSD1306 | Use TDS on GPIO 4, DS18B20 DATA on GPIO 10 with its pull-up, the OLED, and the relay control input on GPIO 11. With the pump disconnected, verify the 2-second dosing pulse and 10-second cooldown around the example 500 ppm threshold. The sketch has no float-switch interlock. |
| [system_post](sketches/system_post/system_post.ino) | 8.10 | GravityTDS + DFRobot_ESP_PH_WITH_ADC + OneWire + DallasTemperature + DHT sensor library by Adafruit + Adafruit AS726x + Adafruit GFX + Adafruit SSD1306 | Connect the OLED and AS7262 to SDA GPIO 8 / SCL GPIO 9. Connect float GPIO 2, TDS GPIO 4, pH GPIO 5, DHT22 GPIO 7, DS18B20 GPIO 10 with its pull-up, and relay control GPIO 11. Open Serial Monitor and reset to repeat the startup checklist. The relay is driven HIGH for two seconds during the test. |
| [sketch_dec4a](variants/sketch_dec4a/sketch_dec4a.ino) | 8.4.3 | GravityTDS | Uploaded serial TDS variant. Same wiring as `tds_serial`, with a factor of 1.09 and a fixed compensation temperature of 12 °C. |
| [sketch_dec4c](variants/sketch_dec4c/sketch_dec4c.ino) | 8.10 | GravityTDS + DFRobot_ESP_PH_WITH_ADC + OneWire + DallasTemperature + DHT sensor library by Adafruit + Adafruit AS726x + Adafruit GFX + Adafruit SSD1306 | Uploaded POST variant. Same procedure as `system_post`, with a TDS calibration factor of 1.08. |

### Calibrate pH

For the standalone pH examples, select **Newline** in Serial Monitor. Send `enterph` for help. Rinse the probe, place it in pH 7 buffer, wait for a stable reading and send `calph7`. Rinse again, place it in pH 4 buffer, wait for stability and send `calph4`. Use `showph` to check the stored voltages and `resetph` to restore the sketch defaults. The POST uses a separate pH library and GPIO 5, whereas these examples use GPIO 1 and ESP32 Preferences.

### Check the pump

Bench-test the relay with its pump supply disconnected before running either pump demo, the dosing sketch, or POST. Verify the real relay polarity before connecting the pump. The examples command HIGH for ON and LOW for OFF. The handbook's serial-pump listing has conflicting polarity comments. The sketch preserves the executed logic and corrects those comments.

## Source and variants

- `sketch_dec4a.ino` and `sketch_dec4c.ino` are carried as variants because their calibration constants differ from the handbook (serial TDS factor 1.09 / fixed temperature 12 °C versus 1.20 / 18.3 °C, and POST TDS factor 1.08 versus 1.20).
- `sketch_dec4b.ino` matches the handbook's pH/OLED code after whitespace normalization and is represented by [ph_oled](sketches/ph_oled/ph_oled.ino).
- The handbook's serial-only pH block repeats its opening and skips part of the program. The [preserved fragment](source-notes/ph_serial_handbook_fragment.txt) shows the source text. The reconstructed sketch uses the printed 30-sample voltage calculation, the pH 7 and pH 4 defaults, and the calibration commands from the pH/OLED counterpart.
- Page headers and captions embedded in the code, and line wraps introduced by document pagination, were cleaned. The two uploaded variants were recovered from text, so their original byte-for-byte formatting was not verified. These sketches still require verification against the actual ESP32 board package, libraries and connected hardware.

The handbook credits Fátima Pais, Luís Soares, Sérgio Pereira, Maria Robalo, Nuno Arsénio, Manuel Russo and Francisco Soares. Confirm permission to republish the handbook code before making the repository public. No repository license has been assigned.

## Upload to GitHub

Extract the ZIP and use the contents of the extracted folder as the repository root. Add `README.md`, `.gitignore`, `sketches/`, `variants/` and `source-notes/` in one commit so the README links and Arduino folder names stay intact. The extraction preserves each sketch as a separate program.

## Local LAN monitor

Open [hydroponic_lan_monitor.ino](sketches/hydroponic_lan_monitor/hydroponic_lan_monitor.ino) to run the continuous, read-only monitor based on the uploaded POST variant. It uses the hardware and extra libraries from the POST row above, including the pH input on GPIO 5 and TDS factor 1.08. The ESP32 board package supplies WiFi and WebServer. Use a three-wire, externally powered DS18B20 for the non-blocking conversions.

1. Copy [secrets.example.h](sketches/hydroponic_lan_monitor/secrets.example.h) to `secrets.h` in the same folder and enter your 2.4 GHz Wi-Fi SSID and password. Git ignores the local credentials file. With the template defaults, the sketch runs as an OLED monitor.
2. Upload the sketch and open Serial Monitor at 115200 baud. On connection, the monitor prints the dashboard IP and shows it on the OLED. From a device that can reach the ESP32 on the LAN, open `http://<ESP32-IP>/`. Guest network isolation can prevent access. A DHCP reservation on the router can keep the address stable.
3. Check air temperature and humidity, water temperature and level, TDS, estimated EC, pH and probe voltage, and the six raw spectral channels. The dashboard refreshes about every two seconds. The same values and their status are available at `/api/readings`.
4. Move the float switch to confirm both states. Open means low-level alarm and can also mean a disconnected switch. Check the analog readings with reference solutions. Near-zero TDS and pH probe voltage below 100 mV are treated as unavailable for the corresponding calculated reading. The 25 °C fallback appears when the water probe has no current valid reading.
5. Interrupt Wi-Fi and confirm the OLED keeps updating. Restore Wi-Fi and reopen the printed address if the router assigned a new one. With the pump supply disconnected, verify the relay remains off on boot and reconnection. The firmware commands GPIO 11 LOW with the handbook's active-high relay assumption. The displayed pump command is software state. There is no physical relay feedback.

Use this HTTP dashboard on a trusted LAN. Keep port 80 off the internet. This monitoring sketch does not run automatic dosing. The POST and dosing sketches remain separately selectable.

## HAI MQTT with local monitoring

The [combined HAI monitor](sketches/hydroponic_hai_monitor/README.md) publishes air temperature and humidity to the HAI platform and serves the full station dashboard on the ESP32-S3. Its setup guide covers the HAI station credentials, sensor mapping and TLS certificate.
