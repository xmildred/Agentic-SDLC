#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// --- Pin Definitions ---
const int ONE_WIRE_BUS = 19; // DS18B20 data pin connected to GPIO19

// --- LCD Definitions ---
// Set the LCD address to 0x27 for a 16 chars and 2 line display
// This is a common address, check your specific module if it doesn't work (could be 0x3F)
const int LCD_ADDR = 0x27;
const int LCD_COLS = 16;
const int LCD_ROWS = 2;

// --- Temperature Sensor Setup ---
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// --- LCD Setup ---
LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);

// --- Timing Variables ---
unsigned long previousMillis = 0;
const long interval = 60000; // Update interval: 60 seconds (60000 milliseconds)

void setup() {
  Serial.begin(115200);
  Serial.println("IoT Temperature Monitor - Starting Up...");

  // Initialize I2C communication for LCD
  // ESP32 default SDA=GPIO21, SCL=GPIO22 matches pinmap
  Wire.begin(); 
  
  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Initializing...");
  Serial.println("LCD Initialized.");

  // Initialize temperature sensor
  sensors.begin();
  Serial.println("DS18B20 Sensor Initialized.");

  // Check if any devices are found
  if (sensors.getDeviceCount() == 0) {
    Serial.println("No DS18B20 sensors found!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("No Sensor Found!");
    while(true); // Halt execution if no sensor is found, critical for goal 1.
  }
  
  // You can optionally print the address of the found sensor(s)
  // DeviceAddress tempSensorAddress;
  // if (sensors.getAddress(tempSensorAddress, 0)) {
  //   Serial.print("Found DS18B20 sensor with address: ");
  //   for (uint8_t i = 0; i < 8; i++) {
  //     Serial.print(tempSensorAddress[i] < 16 ? "0" : "");
  //     Serial.print(tempSensorAddress[i], HEX);
  //   }
  //   Serial.println();
  // }
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Temp Monitor Ready");
  Serial.println("Setup Complete. Ready to measure.");
  delay(2000); // Show "Ready" message for 2 seconds
  lcd.clear();
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis; // Update the last time we measured

    Serial.print("Requesting temperatures...");
    sensors.requestTemperatures(); // Send the command to get temperatures
    Serial.println("DONE");

    // Read temperature from the first sensor found (index 0)
    float temperatureC = sensors.getTempCByIndex(0);

    // Check if the reading was successful
    if (temperatureC != DEVICE_DISCONNECTED_C) {
      Serial.print("Temperature: ");
      Serial.print(temperatureC);
      Serial.println(" \xC2\xB0C"); // Degree symbol

      // --- Display on LCD ---
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Room Temp:");
      lcd.setCursor(0, 1);
      lcd.print(temperatureC, 1); // Display temperature with 1 decimal place
      lcd.print(" C");

    } else {
      Serial.println("Error: Could not read temperature data!");
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Temp Sensor Err!");
    }
  }
  // No delay here, allows the loop to run freely and check the timer.
}