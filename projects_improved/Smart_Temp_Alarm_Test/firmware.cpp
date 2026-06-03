```cpp
#include <DHT.h>            // Required for DHT11 temperature sensor
#include <LiquidCrystal_I2C.h> // Required for I2C LCD display
#include <Wire.h>           // Required for I2C communication

// --- Pin Definitions (Strictly adhering to BOM and Pin Map) ---
#define DHT_PIN         2  // Digital Pin 2 for DHT11 Data
#define BUZZER_PIN      3  // Digital Pin 3 for Active Buzzer Control
#define BUTTON_PIN      4  // Digital Pin 4 for Alarm Reset Button

// --- Sensor Type ---
#define DHT_TYPE        DHT11 // Type of DHT sensor used

// --- Alarm Threshold ---
#define TEMP_ALARM_THRESHOLD_C 30.0 // Temperature in Celsius to trigger alarm

// --- Timing Constants ---
#define READING_INTERVAL_MS (30 * 1000) // Read temperature every 30 seconds
#define DEBOUNCE_DELAY_MS   50          // Debounce delay for button press
#define BUZZER_TOGGLE_MS    500         // Buzzer blinks every 500ms when active

// --- Global Objects ---
DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2); // I2C address 0x27, 16 columns, 2 rows (common address, may vary)

// --- Global Variables ---
float currentTemperature = 0.0;     // Stores the last read temperature
unsigned long lastReadingTime = 0;  // Timestamp of the last temperature reading
bool alarmActive = false;           // True if temperature is above threshold
bool buzzerSilenced = false;        // True if the buzzer has been silenced by button
unsigned long lastButtonPressTime = 0; // Timestamp for button debouncing
unsigned long lastBuzzerToggleTime = 0; // Timestamp for non-blocking buzzer blinking
bool buzzerState = LOW;             // Current physical state of the buzzer (HIGH/LOW)

void setup() {
  // Initialize Serial communication for debugging (optional, but good practice)
  Serial.begin(9600);
  Serial.println("\n--- Temperature Alarm Device Initializing ---");

  // Initialize DHT sensor
  dht.begin();
  Serial.println("DHT sensor initialized.");

  // Initialize I2C LCD
  lcd.init();      // Initialize the LCD
  lcd.backlight(); // Turn on the LCD backlight
  lcd.print("Temp Alarm Ready");
  lcd.setCursor(0, 1);
  lcd.print("Waiting for temp");
  Serial.println("LCD initialized.");

  // Configure Buzzer pin as output and ensure it's off initially
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  Serial.println("Buzzer pin configured.");

  // Configure Button pin as input with internal pull-up resistor
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  Serial.println("Button pin configured with INPUT_PULLUP.");
}

void loop() {
  // --- Temperature Reading Logic ---
  // Check if it's time to take a new temperature reading
  if (millis() - lastReadingTime >= READING_INTERVAL_MS) {
    currentTemperature = dht.readTemperature(); // Read temperature in Celsius

    if (isnan(currentTemperature)) {
      // Handle sensor reading failure
      Serial.println("ERROR: Failed to read from DHT sensor!");
      lcd.setCursor(0, 0);
      lcd.print("DHT Error!      "); // Clear and display error on LCD
      lcd.setCursor(0, 1);
      lcd.print("Retry...        ");
    } else {
      // Sensor reading successful
      Serial.print("Temperature: ");
      Serial.print(currentTemperature);
      Serial.println(" *C");

      // Update LCD with current temperature
      lcd.setCursor(0, 0);
      lcd.print("Temp: ");
      lcd.print(currentTemperature, 1); // Display with 1 decimal place
      lcd.print((char)223);             // Degree symbol character
      lcd.print("C   ");              // Clear remaining space on line 1

      // Check if temperature exceeds the alarm threshold
      if (currentTemperature > TEMP_ALARM_THRESHOLD_C) {
        if (!alarmActive) { // If alarm just became active
          alarmActive = true;
          buzzerSilenced = false; // Reset silenced state when alarm triggers
          Serial.println("ALARM: Temperature too high!");
        }
        lcd.setCursor(0, 1);
        lcd.print("ALARM! (>30C)   "); // Update LCD with alarm status
      } else {
        // Temperature is normal
        if (alarmActive) { // If alarm was active and now resolved
          Serial.println("INFO: Temperature normal. Alarm cleared.");
        }
        alarmActive = false;         // Clear alarm state
        buzzerSilenced = false;      // Reset silenced state when temp drops
        digitalWrite(BUZZER_PIN, LOW); // Ensure buzzer is off
        buzzerState = LOW;           // Reset buzzer internal state
        lcd.setCursor(0, 1);
        lcd.print("Normal temp     "); // Update LCD with normal status
      }
    }
    lastReadingTime = millis(); // Update timestamp for the last reading
  }

  // --- Button Handling for Alarm Silencing ---
  // The button is wired to pull LOW when pressed (due to INPUT_PULLUP)
  int buttonRead = digitalRead(BUTTON_PIN);

  // Check for button press with debouncing
  if (buttonRead == LOW && (millis() - lastButtonPressTime > DEBOUNCE_DELAY_MS)) {
    // Button is pressed and debounced
    if (alarmActive && !buzzerSilenced) {
      // If alarm is active and buzzer is not yet silenced, silence it
      buzzerSilenced = true;
      digitalWrite(BUZZER_PIN, LOW); // Immediately turn off buzzer
      buzzerState = LOW;           // Reset buzzer internal state
      Serial.println("INFO: Alarm silenced by button.");
      lcd.setCursor(0, 1);
      lcd.print("ALARM! SILENCED "); // Update LCD to reflect silenced state
    }
    lastButtonPressTime = millis(); // Update timestamp for last button press
  }

  // --- Buzzer Control Logic ---
  if (alarmActive && !buzzerSilenced) {
    // Blink buzzer if alarm is active and not silenced
    if (millis() - lastBuzzerToggleTime >= BUZZER_TOGGLE_MS) {
      buzzerState = !buzzerState;       // Toggle buzzer state
      digitalWrite(BUZZER_PIN, buzzerState); // Apply state to buzzer pin
      lastBuzzerToggleTime = millis();  // Update timestamp for last toggle
    }
  } else {
    // Ensure buzzer is off if no alarm or if alarm is silenced
    if (buzzerState == HIGH) { // Only write if state needs changing to reduce overhead
      digitalWrite(BUZZER_PIN, LOW);
      buzzerState = LOW; // Update internal state
    }
  }
}
```