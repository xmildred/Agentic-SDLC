// Include necessary libraries
#include <Wire.h> // Required for I2C communication
#include <Adafruit_Sensor.h> // Required by Adafruit BME280 library
#include <Adafruit_BME280.h> // For the BME280 temperature sensor
#include <LiquidCrystal_I2C.h> // For the 16x2 I2C LCD display

// --- I2C Device Addresses ---
// BME280 sensor I2C address (common values are 0x76 or 0x77)
#define BME280_I2C_ADDRESS 0x76 

// LCD I2C address (common values are 0x27 or 0x3F)
#define LCD_I2C_ADDRESS 0x27 
#define LCD_COLUMNS 16
#define LCD_ROWS 2

// --- Object Instantiation ---
// Create a BME280 sensor object
Adafruit_BME280 bme;

// Create an LCD object
// The pins are defined internally by the LiquidCrystal_I2C library for the PCF8574
// and connected to the MCU's default I2C pins (A4/A5 on ATmega328P).
LiquidCrystal_I2C lcd(LCD_I2C_ADDRESS, LCD_COLUMNS, LCD_ROWS);

// --- Constants ---
const unsigned long MEASUREMENT_INTERVAL_MS = 60000; // 1 minute in milliseconds

void setup() {
  // Initialize Serial communication for debugging (optional, but good practice)
  Serial.begin(9600);
  while (!Serial); // Wait for Serial Monitor to open for some boards
  Serial.println("IoT Temperature Monitor - Starting up...");

  // Initialize BME280 sensor
  if (!bme.begin(BME280_I2C_ADDRESS)) {
    Serial.println("Could not find a valid BME280 sensor, check wiring, address!");
    while (1); // Halt if sensor not found
  }
  Serial.println("BME280 sensor initialized.");
  // Configure BME280 to optimize for low power, since readings are infrequent
  bme.setSampling(Adafruit_BME280::MODE_FORCED, // Use forced mode for single readings
                  Adafruit_BME280::SAMPLING_X1, // temperature sampling
                  Adafruit_BME280::SAMPLING_X0, // pressure sampling (off)
                  Adafruit_BME280::SAMPLING_X0, // humidity sampling (off)
                  Adafruit_BME280::FILTER_OFF,  // filter off
                  Adafruit_BME280::STANDBY_MS_0_5); // standby time off
  

  // Initialize LCD
  lcd.init();      // Initialize the LCD
  lcd.backlight(); // Turn on the backlight
  Serial.println("LCD initialized.");

  // Display a startup message on the LCD
  lcd.setCursor(0, 0);
  lcd.print("IoT Temp Monitor");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");
  delay(2000); // Show message for a bit
  lcd.clear();
}

void loop() {
  // Trigger a forced measurement for the BME280 (needed in forced mode)
  bme.takeForcedMeasurement();

  // Read temperature from BME280
  float temperatureC = bme.readTemperature(); // Temperature in Celsius
  // float temperatureF = bme.readTemperature() * 1.8 + 32; // Temperature in Fahrenheit

  // --- Display Temperature on LCD ---
  lcd.clear(); // Clear previous display content
  lcd.setCursor(0, 0);
  lcd.print("Room Temperature:");
  lcd.setCursor(0, 1);
  
  if (isnan(temperatureC)) {
    lcd.print("Failed to read temp");
    Serial.println("Failed to read temperature from BME280!");
  } else {
    lcd.print(temperatureC, 2); // Print temperature with 2 decimal places
    lcd.print(" C");
    // You could also print Fahrenheit:
    // lcd.print(temperatureF, 2);
    // lcd.print(" F");
    Serial.print("Temperature: ");
    Serial.print(temperatureC);
    Serial.println(" *C");
  }

  // Wait for the specified interval before the next measurement
  delay(MEASUREMENT_INTERVAL_MS);
}