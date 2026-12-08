# pH calibration in the two new monitor sketches

| Sketch folder | Local web server | HAI MQTT | Serial pH calibration |
| --- | --- | --- | --- |
| [hydroponic_lan_monitor_ph_cal](sketches/hydroponic_lan_monitor_ph_cal/) | Yes | No | GPIO 5 |
| [hydroponic_hai_monitor_ph_cal](sketches/hydroponic_hai_monitor_ph_cal/) | Yes | Optional | GPIO 5 |

The existing sketches, variants and source notes are included. The MQTT-only HAI sketch is the standalone adaptation already published in the repository. The incomplete printed pH fragment is in `source-notes/`. Its executable reconstruction remains in `sketches/ph_serial_reconstructed/`.

## Configure and calibrate

1. Open the `.ino` whose name matches your new sketch folder. Install the same sensor libraries as for the original monitor, including [GreenPonik's DFRobot_ESP_PH_WITH_ADC](https://github.com/GreenPonik/DFRobot_ESP_PH_WITH_ADC_BY_GREENPONIK). Use that library's version with the three-argument `calibration(voltage, temperature, command)` overload. Configure Wi-Fi in the local `secrets.h` from the example. For HAI MQTT setup see the README in the HAI sketch folder.
2. Upload to ESP32-S3 with the probe on **GPIO 5**. Open Serial Monitor at **115200 baud** with **Newline** enabled.
3. Put the probe into **pH 7.00** buffer and wait until the probe voltage is stable. Send `ENTERPH`, then `CALPH`. Confirm that the library recognized **7.0**. Keep the probe in the same buffer and send `EXITPH`. Confirm a successful save.
4. Rinse the probe, place it in **pH 4.00** buffer, and repeat **`ENTERPH` → `CALPH` → `EXITPH`**. Confirm that the library recognized **4.0** before saving. Save each point in its own session.
5. Check both buffers again using the dashboard at the IP shown on the OLED or Serial Monitor. Restart the ESP32 and repeat the check to confirm both points were retained in EEPROM.

The library identifies a buffer from its voltage and was documented with an ADS1115. These sketches use the ESP32-S3 ADC. If the library reports a buffer error or identifies the wrong buffer, skip the save and check the raw mV reading, sensor board and wiring. Restarting before `EXITPH` discards the unsaved calibration point. The `showph` values from the reconstructed example are separate.

TDS/EC sampling pauses while the pH calibration session is active, because the TDS library may also read serial commands. The web server stays active. During calibration, the pH shown is that of the probe in the buffer. Return the probe to the reservoir after checking both points.
