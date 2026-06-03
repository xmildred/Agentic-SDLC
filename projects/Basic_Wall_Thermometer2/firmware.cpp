#include <Wire.h>               // Required for I2C communication with the LCD
#include <LiquidCrystal_I2C.h>  // Library for I2C LCD
#include <DHT.h>                // Library for DHT11 sensor

// --- Pin Definitions ---
#define DHTPIN 2      // DHT11 Data pin connected to Arduino Digital Pin 2 (PD2)
#define DHTTYPE DHT11 // DHT 11 sensor type

// --- I2C LCD Definitions ---
// Assumed I2C address for PCF8574. Common values are 0x27 or 0x3F.
// If the LCD doesn't initialize, this value might need to be adjusted.
#define LCD_I2C_ADDRESS 0x27
#define LCD_COLS 16
#define LCD_ROWS 2

// --- Timing Definitions ---
#define SENSING_INTERVAL_MS 60000 // Sense every 60 seconds (1 minute)

// --- Global Objects ---
DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(LCD_I2C_ADDRESS, LCD_COLS, LCD_ROWS);

unsigned long previousMillis = 0; // Stores last time temperature was updated

void setup() {
  // Initialize I2C communication
  Wire.begin();

  // Initialize the LCD
  lcd.init();
  lcd.backlight(); // Turn on the backlight

  // Display startup message
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Environmental");
  lcd.setCursor(0, 1);
  lcd.print("Monitor Init...");

  // Give some time for user to see the message, then clear for first reading
  delay(2000);
  lcd.clear();

  // Initialize the DHT sensor
  dht.begin();

  // Perform an initial sensor read and display immediately
  readAndDisplayTemperature();
  previousMillis = millis(); // Set initial timestamp after first successful read
}

void loop() {
  unsigned long currentMillis = millis();

  // Check if it's time to read the sensor again
  if (currentMillis - previousMillis >= SENSING_INTERVAL_MS) {
    previousMillis = currentMillis; // Save the last time the sensor was read

    readAndDisplayTemperature();
  }
  // The loop is kept non-blocking, allowing for future extensions or more complex tasks
  // without interfering with the timing of the temperature sensing.
}

void readAndDisplayTemperature() {
  // Read temperature in Celsius from the DHT11 sensor
  float t = dht.readTemperature();

  // Check if any reads failed (e.g., sensor not connected or faulty)
  if (isnan(t)) { // isnan() checks if the value is 'Not-a-Number'
    lcd.setCursor(0, 0);
    lcd.print("DHT11 Error!");
    lcd.setCursor(0, 1);
    lcd.print("Check wiring.");
    return; // Exit the function early if there's an error
  }

  // Display temperature on the first line of the LCD
  lcd.setCursor(0, 0); // Start at column 0, row 0
  lcd.print("Temp: ");
  lcd.print(t, 1); // Print temperature with 1 decimal place
  lcd.print((char)223); // ASCII code for the degree symbol
  lcd.print("C  "); // Add spaces to overwrite any lingering characters

  // Clear the second line to keep the display clean, as humidity is not required.
  lcd.setCursor(0, 1);
  lcd.print("                "); // Print 16 spaces to clear the line
}
