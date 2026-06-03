#include <avr/io.h>
#include <util/delay.h>
#include <stdbool.h> // For bool type

// Define CPU frequency for _delay_ms()
#define F_CPU 16000000UL 

// Pin Definitions
#define SOIL_MOISTURE_ADC_CHANNEL 0 // ADC0 / PC0
#define RED_LED_PIN PD5             // Digital Pin 5
#define GREEN_LED_PIN PD6           // Digital Pin 6

// Moisture Threshold (Adjust based on sensor calibration and desired moisture level)
// Assuming higher ADC value means drier soil.
// Range 0-1023. A value around 600-700 might be "dry".
#define MOISTURE_THRESHOLD 650 

// Function Prototypes
void setup(void);
uint16_t readADC(uint8_t channel);

int main(void) {
    setup();

    while (1) {
        // Read soil moisture sensor
        uint16_t moisture_value = readADC(SOIL_MOISTURE_ADC_CHANNEL);

        // Conditional logic for LEDs
        if (moisture_value > MOISTURE_THRESHOLD) {
            // Soil is dry (moisture below threshold)
            PORTD |= (1 << RED_LED_PIN);   // Turn Red LED ON
            PORTD &= ~(1 << GREEN_LED_PIN); // Turn Green LED OFF
        } else {
            // Soil has sufficient moisture (at or above threshold)
            PORTD &= ~(1 << RED_LED_PIN);  // Turn Red LED OFF
            PORTD |= (1 << GREEN_LED_PIN); // Turn Green LED ON
        }

        // Wait for 5 seconds before the next reading
        _delay_ms(5000); 
    }
    return 0;
}

void setup(void) {
    // 1. Configure LED pins as outputs
    DDRD |= (1 << RED_LED_PIN) | (1 << GREEN_LED_PIN);
    
    // Initialize LEDs to OFF state
    PORTD &= ~((1 << RED_LED_PIN) | (1 << GREEN_LED_PIN));

    // 2. Configure ADC
    // Set ADC reference to AVCC with external capacitor at AREF pin
    // (See ATmega328P datasheet, REFS0 bit for AVCC with external cap at AREF)
    ADMUX = (1 << REFS0); 

    // Enable ADC (ADEN), Set Prescaler to 128 (ADPS2, ADPS1, ADPS0 for 16MHz/128 = 125kHz)
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

uint16_t readADC(uint8_t channel) {
    // Select ADC channel (MUX bits in ADMUX register)
    // Clear lower 4 bits (MUX3:0), then set channel
    ADMUX = (ADMUX & 0xF0) | (channel & 0x0F);

    // Start single conversion
    ADCSRA |= (1 << ADSC);

    // Wait for conversion to complete
    while (ADCSRA & (1 << ADSC));

    // Read ADC value (ADCL must be read first, then ADCH, or use ADCW for 16-bit access)
    return ADCW; // ADCW is a 16-bit register that combines ADCL and ADCH
}
