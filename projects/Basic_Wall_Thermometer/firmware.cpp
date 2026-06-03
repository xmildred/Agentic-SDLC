#include <Wire.h> // Required for I2C communication (used by LiquidCrystal_I2C)
#include <LiquidCrystal_I2C.h> // Library for I2C LCD
#include <OneWire.h> // Required for DS18B20 1-Wire communication
#include <DallasTemperature.h> // Library for DS18B20 temperature sensor

// --- Pin Definitions ---
// DS18B20 temperature sensor data pin connected to ESP32 GPIO 4
#define ONE_WIRE_BUS 4 

// --- LCD I2C Configuration ---
// Default I2C addresses for PCF8574 are commonly 0x27 or 0x3F.
// Please verify the correct address for your specific LCD adapter.
#define LCD_ADDRESS 0x27 
#define LCD_COLUMNS 16 // 16 characters per row
#define LCD_ROWS 2     // 2 rows

// --- Timing Configuration ---
// Temperature reading interval: 60 seconds (60000 milliseconds)
const long TEMPERATURE_READ_INTERVAL_MS = 60000;

// --- Global Objects ---
// Setup a oneWire instance to communicate with any OneWire devices (DS18B20)
OneWire oneWire(ONE_WIRE_BUS);

// Pass our oneWire reference to Dallas Temperature library
DallasTemperature sensors(&oneWire);

// Initialize the LiquidCrystal_I2C object with the LCD address, columns, and rows
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS);

// --- Global Variables ---
unsigned long lastTempReadMillis = 0; // Stores the last time temperature was read

void setup() {
  // Initialize Serial communication for debugging purposes
  Serial.begin(115200);
  Serial.println("\nESP32 Temperature Monitor Initializing...");

  // Initialize I2C bus for the LCD.
  // For ESP32, Wire.begin() with no arguments uses default SDA (GPIO 21) and SCL (GPIO 22),
  // which aligns with the hardware architect's pin_map.
  Wire.begin(); 
  
  // Initialize the LCD module
  lcd.init();
  lcd.backlight(); // Turn on the LCD backlight
  lcd.clear();     // Clear the display
  lcd.setCursor(0, 0);
  lcd.print("Temp Monitor");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");
  Serial.println("LCD Initialized.");

  // Start the DS18B20 sensor library
  sensors.begin();
  Serial.println("DS18B20 Sensor Initialized.");
  
  // Optional: Set the resolution of the DS18B20 sensor.
  // Default is 9-bit, offering faster conversion. Higher bits (e.g., 10 or 12) improve accuracy
  // but increase conversion time. For this application, 9-bit is usually sufficient.
  // sensors.setResolution(10); 

  Serial.println("Initialization Complete. Waiting for first temperature reading.");
}

void loop() {
  unsigned long currentMillis = millis(); // Get the current time

  // Check if the defined temperature reading interval has passed
  if (currentMillis - lastTempReadMillis >= TEMPERATURE_READ_INTERVAL_MS) {
    lastTempReadMillis = currentMillis; // Update the last reading time

    Serial.print("Requesting temperatures...");
    sensors.requestTemperatures(); // Send the command to get temperatures from DS18B20
    Serial.println("DONE");

    // Get temperature from the first sensor found on the bus (index 0)
    float temperatureC = sensors.getTempCByIndex(0);

    // Check if the temperature reading was successful
    if (temperatureC != DEVICE_DISCONNECTED_C) {
      Serial.print("Temperature: ");
      Serial.print(temperatureC, 2); // Print temperature with 2 decimal places
      Serial.println(" °C");

      // --- Update LCD Display ---
      lcd.clear(); // Clear previous content
      lcd.setCursor(0, 0);
      lcd.print("Temperature:");
      lcd.setCursor(0, 1);
      lcd.print(temperatureC, 2); // Display temperature with 2 decimal places
      lcd.print(" C");

      // Optional: Add Fahrenheit display if desired
      // float temperatureF = temperatureC * 1.8 + 32.0;
      // lcd.print(" (");
      // lcd.print(temperatureF, 2);
      // lcd.print(" F)");

    } else {
      // Handle error if sensor is disconnected or reading fails
      Serial.println("Error: Could not read temperature data!");
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Temp Sensor Error!");
      lcd.setCursor(0, 1);
      lcd.print("Check Wiring");
    }
  }
  // No delay needed at the end of loop as the temperature reading interval is quite long (60s).
  // This allows the ESP32 to handle other tasks if any were added later.
}
