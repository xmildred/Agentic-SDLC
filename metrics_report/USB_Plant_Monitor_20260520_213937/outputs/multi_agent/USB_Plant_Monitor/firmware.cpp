#include <avr/io.h>
#include <util/delay.h>

// Pin definitions for ATtiny85 (Port B)
#define RED_LED_PIN     PB0 // Pin 5 on DIP8 package
#define GREEN_LED_PIN   PB1 // Pin 6 on DIP8 package

// Moisture threshold (0-1023 range).
// Higher value typically means drier for resistive sensors.
// This value needs calibration based on the actual sensor and soil conditions.
// Let's assume values > THRESHOLD means dry.
#define MOISTURE_THRESHOLD 600

// Measurement interval in milliseconds (5 seconds as per goals)
#define MEASUREMENT_INTERVAL_MS 5000

// Function to initialize ADC
void adc_init() {
    // Set ADC reference to VCC, and select ADC1 (PB2) as input channel.
    // ADMUX: REFS1=0, REFS0=0 -> VCC as reference (default for ATtiny85)
    //        ADLAR=0 -> Right-adjusted result
    //        MUX[3:0] = 0001 -> ADC1 (PB2)
    ADMUX = (0 << ADLAR) | (1 << MUX0); // Select ADC1 (PB2)

    // ADCSRA: ADEN=1 -> Enable ADC
    //         ADPS[2:0] = 110 -> Prescaler of 64 (for 8MHz clock -> 125kHz ADC clock)
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1);
}

// Function to read ADC value from selected channel
uint16_t adc_read() {
    // Start ADC conversion
    ADCSRA |= (1 << ADSC);

    // Wait for conversion to complete
    while (ADCSRA & (1 << ADSC));

    // Return the 10-bit result
    return ADCW; // ADCW is a 16-bit register holding the 10-bit ADC result
}

int main() {
    // Configure LED pins as output
    DDRB |= (1 << RED_LED_PIN) | (1 << GREEN_LED_PIN);

    // Initialize ADC
    adc_init();

    while (1) {
        // Read soil moisture value
        uint16_t moisture_value = adc_read();

        // Apply logic based on moisture threshold
        if (moisture_value > MOISTURE_THRESHOLD) {
            // Soil is dry: Turn Red LED ON, Green LED OFF
            PORTB |= (1 << RED_LED_PIN);
            PORTB &= ~(1 << GREEN_LED_PIN);
        } else {
            // Soil is wet: Turn Green LED ON, Red LED OFF
            PORTB |= (1 << GREEN_LED_PIN);
            PORTB &= ~(1 << RED_LED_PIN);
        }

        // Wait for the next measurement interval
        _delay_ms(MEASUREMENT_INTERVAL_MS);
    }

    return 0; // Should never be reached in an embedded main loop
}
