#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// --- Pin Definitions (from BOM and Pin Map) ---
#define ONE_WIRE_BUS_PIN    27  // DS18B20 DATA pin
#define I2C_SDA_PIN         21  // LCD SDA pin
#define I2C_SCL_PIN         22  // LCD SCL pin
#define BUZZER_PIN          13  // Active Buzzer SIGNAL pin
#define BUTTON_PIN          32  // Momentary Push Button SIGNAL pin

// --- Constants ---
const long MEASUREMENT_INTERVAL_MS = 30000; // 30 seconds
const float ALARM_TEMPERATURE_THRESHOLD = 30.0; // degrees Celsius

// --- Global Variables ---
OneWire oneWire(ONE_WIRE_BUS_PIN);
DallasTemperature sensors(&oneWire);

// Set the LCD address (commonly 0x27 or 0x3F, check your specific module)
// For PCF8574-based I2C LCDs, 0x27 is very common.
LiquidCrystal_I2C lcd(0x27, 16, 2); 

float currentTemperatureC = 0.0;
unsigned long lastTempReadMillis = 0;
bool alarmTriggered = false;
bool alarmSilencedByButton = false;

// Function to update the LCD display
void updateLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Temp: ");
  lcd.print(currentTemperatureC, 1); // Display temperature with 1 decimal place
  lcd.print((char)223); // Degree symbol
  lcd.print("C");

  lcd.setCursor(0, 1);
  if (alarmTriggered && !alarmSilencedByButton) {
    lcd.print("!!! ALARM !!!");
  } else if (alarmTriggered && alarmSilencedByButton) {
    lcd.print("ALARM (Silenced)");
  } else {
    lcd.print("Status: OK");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("IoT Temperature Monitor starting...");

  // Initialize I2C communication
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN); // Specify SDA and SCL pins for ESP32

  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.print("Initializing...");
  delay(1000); // Give LCD time to stabilize

  // Initialize DS18B20 sensor
  sensors.begin();
  sensors.setResolution(10); // 10-bit resolution for faster reads (0.25 C precision)
  Serial.print("Found DS18B20 devices: ");
  Serial.println(sensors.getDeviceCount());
  if (sensors.getDeviceCount() == 0) {
    Serial.println("No DS18B20 sensors found! Check wiring.");
    lcd.clear();
    lcd.print("Sensor Error!");
    while(true); // Halt if sensor not found, as it's critical
  }
  
  // Configure Buzzer pin
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW); // Ensure buzzer is off initially

  // Configure Button pin with internal pull-up resistor
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  lastTempReadMillis = millis() - MEASUREMENT_INTERVAL_MS; // Force an immediate reading
  updateLCD(); // Initial display update
}

void loop() {
  // --- Temperature Measurement ---
  if (millis() - lastTempReadMillis >= MEASUREMENT_INTERVAL_MS) {
    Serial.println("Requesting temperatures...");
    sensors.requestTemperatures(); // Send the command to get temperatures
    currentTemperatureC = sensors.getTempCByIndex(0); // Get temperature from the first sensor

    if (currentTemperatureC == DEVICE_DISCONNECTED_C) {
      Serial.println("Error: Could not read temperature data");
      lcd.setCursor(0, 0);
      lcd.print("Read Error!");
      lcd.setCursor(0, 1);
      lcd.print("Check Sensor");
    } else {
      Serial.print("Temperature: ");
      Serial.print(currentTemperatureC);      Serial.println(" C");

      // Check alarm condition
      if (currentTemperatureC > ALARM_TEMPERATURE_THRESHOLD) {
        alarmTriggered = true;
      } else {
        alarmTriggered = false;
        alarmSilencedByButton = false; // Reset silence flag if temperature drops below threshold
      }
      updateLCD(); // Update LCD after new reading
    }
    lastTempReadMillis = millis(); // Reset timer
  }

  // --- Buzzer Control ---
  if (alarmTriggered && !alarmSilencedByButton) {
    digitalWrite(BUZZER_PIN, HIGH); // Turn buzzer ON
  } else {
    digitalWrite(BUZZER_PIN, LOW);  // Turn buzzer OFF
  }

  // --- Button Control (Alarm Reset) ---
  // Simple debounce logic for button press
  static unsigned long lastButtonPressMillis = 0;
  const unsigned long DEBOUNCE_DELAY_MS = 50;

  if (digitalRead(BUTTON_PIN) == LOW) { // Button is pressed (active low with pull-up)
    if (millis() - lastButtonPressMillis > DEBOUNCE_DELAY_MS) {
      if (alarmTriggered) { // Only silence if an alarm condition currently exists
        alarmSilencedByButton = true;
        Serial.println("Alarm silenced by button press.");
        updateLCD(); // Update LCD to show silenced status
      }
      lastButtonPressMillis = millis();
    }
  }
}
