#include <avr/io.h>
#include <util/delay.h>

// Define the CPU frequency for _delay_ms() to function correctly
#ifndef F_CPU
#define F_CPU 16000000UL // 16 MHz Crystal
#endif

// Define LED pins on Port B
#define RED_LED_PIN PB0
#define GREEN_LED_PIN PB1

// Define ADC channel for soil moisture sensor on Port C
#define SOIL_MOISTURE_ADC_CHANNEL 0 // Corresponds to ADC0 (PC0)

// Define moisture threshold (0-1023 for 10-bit ADC).
// This value is highly dependent on sensor calibration and desired soil wetness.
// Assuming a higher ADC value means dryer soil:
// If ADC_VALUE > DRY_THRESHOLD, soil is too dry (RED LED).
// If ADC_VALUE <= DRY_THRESHOLD, soil is moist enough (GREEN LED).
#define DRY_THRESHOLD 600 // Example value, requires calibration based on sensor and soil

/**
 * @brief Initializes the Analog-to-Digital Converter (ADC).
 * Sets the voltage reference and prescaler for optimal operation.
 */
void adc_init() {
    // Select Vref = AVCC with external capacitor at AREF pin (REFS0 bit set)
    // Default to ADC0 as the initial input channel (MUX bits 0-3 cleared)
    ADMUX = (1 << REFS0); 

    // Enable ADC (ADEN bit set)
    // Set ADC prescaler to 128 (ADPS2, ADPS1, ADPS0 bits set)
    // For a 16MHz F_CPU, this results in an ADC clock of 16MHz/128 = 125kHz,
    // which is within the recommended range of 50kHz-200kHz for 10-bit resolution.
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

/**
 * @brief Reads the analog value from a specified ADC channel.
 * @param channel The ADC channel to read (0-5 for ATmega328P).
 * @return The 10-bit digital value read from the ADC (0-1023).
 */
uint16_t read_adc(uint8_t channel) {
    // Select the ADC channel by masking the lower 4 bits of ADMUX
    // and ORing with the new channel. Keeps the Vref setting.
    ADMUX = (ADMUX & 0xF0) | (channel & 0x0F); 

    // Start the ADC conversion (ADSC bit set)
    ADCSRA |= (1 << ADSC);

    // Wait for the conversion to complete by polling the ADSC bit.
    // It will clear automatically once conversion is done.
    while (ADCSRA & (1 << ADSC));

    // Return the 10-bit ADC value (ADCL must be read before ADCH)
    return ADC; 
}

int main() {
    // --- Pin Initialization --- 
    // Set PB0 (Red LED) and PB1 (Green LED) as output pins.
    DDRB |= (1 << RED_LED_PIN) | (1 << GREEN_LED_PIN);

    // Initial state: Ensure both LEDs are off.
    PORTB &= ~((1 << RED_LED_PIN) | (1 << GREEN_LED_PIN));

    // --- ADC Initialization ---
    adc_init();

    uint16_t moisture_value; // Variable to store the sensor reading

    // --- Main application loop ---
    while (1) {
        // Read the soil moisture sensor value from the assigned ADC channel
        moisture_value = read_adc(SOIL_MOISTURE_ADC_CHANNEL);

        // Apply functional logic based on the predefined moisture threshold
        if (moisture_value > DRY_THRESHOLD) {
            // Soil is too dry (ADC value is higher than threshold)
            PORTB |= (1 << RED_LED_PIN);     // Turn on Red LED
            PORTB &= ~(1 << GREEN_LED_PIN); // Turn off Green LED
        } else {
            // Soil is moist enough (ADC value is at or below threshold)
            PORTB |= (1 << GREEN_LED_PIN);  // Turn on Green LED
            PORTB &= ~(1 << RED_LED_PIN);   // Turn off Red LED
        }

        // Wait for 3 seconds before taking the next sensor reading.
        // This fulfills the 'every 2-5 seconds' measurement frequency requirement.
        _delay_ms(3000); 
    }

    return 0; // The program should theoretically never reach this point
}
