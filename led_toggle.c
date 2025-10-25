// Include header file for LPC2148 microcontroller register definitions
#include <LPC214x.h>

// Define LED pin number - P0.10 (Pin 10 of Port 0)
#define LED 10

/*
 * Function: delay_ms
 * ------------------
 * Creates a delay in milliseconds (approximate).
 *
 * Parameters:
 *    dlyMS: Number of milliseconds to delay
 *
 * Note:
 *    This is a simple software delay. The delay value (multiplied by 12000) is
 *    derived based on an assumed system clock (usually 12 MHz x PLL multiplier).
 *    Accuracy depends on actual clock configuration.
 */
void delay_ms(unsigned int dlyMS)
{
    // Multiply by 12000 to get approximate millisecond delay at 12MHz
    dlyMS *= 12000;
    
    // Simple loop-based delay (blocking delay)
    while(dlyMS--);
}

/*
 * Function: main
 * --------------
 * Entry point of the program.
 * Toggles an LED connected to P0.10 on and off with a delay of 1 second.
 */
int main()
{
    // Configure P0.10 as output pin by setting bit 10 in IODIR0 register
    // IODIR0: GPIO Port 0 Direction Control Register
    // Setting a bit to '1' configures the corresponding pin as output
    // Setting a bit to '0' configures the corresponding pin as input
    IODIR0 = 1 << LED;
    
    // Infinite loop for continuous LED blinking
    while(1)
    {
        // Turn ON the LED (Active Low) by setting P0.10 low 
        // IOSET0: GPIO Port 0 Output Set Register
        // Writing '1' to a bit position sets the corresponding pin HIGH
        // Writing '0' has no effect on the pin state
        IOCLR0 = 1 << LED;
        
        // Wait for 1 second (LED ON time)
        delay_ms(1000);
        
        // Turn OFF the LED (Active Low) by setting P0.10 high
        // IOCLR0: GPIO Port 0 Output Clear Register  
        // Writing '1' to a bit position clears the corresponding pin (sets LOW)
        // Writing '0' has no effect on the pin state
        IOSET0 = 1 << LED;
        
        // Wait for 1 second (LED OFF time)
        delay_ms(1000);
		}
    
}

