#include <DallasTemperature.h>
#include <OneWire.h>

// --- Hardware Configuration ---
// The GPIO pin connected to the yellow/data wire of the DS18B20.
#define DS18B20_PIN 10

// --- Component Instances ---
// Setup a oneWire instance to communicate with any OneWire devices
OneWire oneWire(DS18B20_PIN);
// Pass our oneWire reference to the Dallas Temperature sensor library
DallasTemperature ds18b20(&oneWire);

void setup() {
 // Initialize the Serial Monitor
 Serial.begin(115200);
 delay(1000);
  // Initialize the sensor
 ds18b20.begin();
  Serial.println("--- Isolated Diagnostic Test: DS18B20 Water Temperature ---");
 Serial.println("[INFO] Monitoring water temperature...");
}

void loop() {
 // 1. Request Data
 // Send the global command for all devices on the bus to calculate temperature


 ds18b20.requestTemperatures();
  // 2. Fetch the calculated temperature in Celsius.
 // We use index '0' because it is the first (and only) sensor on this specific wire.
 float waterTempC = ds18b20.getTempCByIndex(0);

 // 3. Hardware Error Handling
 // If the sensor is unplugged or the pull-up resistor is missing,
 // the library returns a specific error constant (typically -127 C).
 if (waterTempC == DEVICE_DISCONNECTED_C) {
   Serial.println("[ERROR] DS18B20 disconnected! Check your wiring and the Pull-up resistor.");
 } else {
   // 4. Print valid readings
   Serial.print("[STATUS] Water System -> Temp: ");
   Serial.print(waterTempC, 1); // 1 decimal place precision
   Serial.println(" C");
 }

 // Wait 1 second before the next reading
 delay(1000);
}
