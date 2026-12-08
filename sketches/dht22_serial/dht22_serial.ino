#include <Arduino.h>
#include <DHT.h>

// --- Hardware Configuration ---
#define PIN_DHT 7       // GPIO pin connected to the sensor's data line
#define DHTTYPE DHT22   // Define the exact sensor model (DHT11 or DHT22)

// --- Component Instances ---
// Instantiate the sensor object
DHT dht(PIN_DHT, DHTTYPE);

void setup() {
  // Initialize the Serial Monitor
  Serial.begin(115200);
  delay(1000);

    // Start the communication with the sensor
    dht.begin();

    Serial.println("--- Isolated Diagnostic Test: DHT22 Air Sensor ---");
    Serial.println("[INFO] Monitoring air environment...");
}

void loop() {
  // 1. Sensor Polling Delay



  // The DHT22 is a slow sensor and requires at least a 2-second delay between readings.
  // Polling it faster will result in data corruption or timeouts.
  delay(2000);

    // 2. Read Data
    // Read relative humidity (%) and temperature (Celsius)
    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature();

    // 3. Hardware Error Handling
    // Check if any reading failed (returrns NaN - Not a Number).
    // This is highly common if a wire is loose or the pull-up resistor is missing.
    if (isnan(humidity) || isnan(temperature)) {
      Serial.println("[ERROR] Failed to read from DHT sensor! Check your wiring.");
      return; // Exit the loop early and try again on the next cycle
    }

    // 4. Output Results
    // Print the successful readings to the Serial Monitor
    Serial.print("[STATUS] Air Environment -> Temp: ");
    Serial.print(temperature, 1);
    Serial.print(" C | Humidity: ");
    Serial.print(humidity, 1);
    Serial.println(" %");
}
