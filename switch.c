// Include LPC214x register definitions for ARM7 LPC2148 microcontroller
#include <LPC214x.h>

// Define pin numbers for LED and switch on Port 0
#define LED 10       // P0.10 connected to an Active Low LED
#define SW  16       // P0.16 connected to a Active Low push-button switch

/**
 * delay_ms: Blocking delay function
 * @param dlyMS: Desired delay in milliseconds
 *
 * Uses a simple loop to generate approximate delay.
 * Assumes a 12 MHz peripheral clock: 
 *   1 loop iteration ˜ 1 µs, so dlyMS×12000 yields ˜ 1ms per unit.
 */
void delay_ms(unsigned int dlyMS)
{
    dlyMS *= 12000;     // Scale for 12 MHz clock
    while (dlyMS--)     // Decrement until zero
        ;
}

int main()
{
    // Configure P0.10 (LED) as output; other pins remain inputs
    // IODIR0: GPIO Port 0 Direction Register
		// 1: output, 0: input
    IODIR0 = 1 << LED;

    // Infinite loop: continuously read switch and update LED
    while (1)
    {
        // Read active low switch state:
        // IOPIN0: GPIO Port 0 Pin Value Register
        // Shift right by SW to move P0.16 to bit0, mask with 1
        // Result = 0 when switch pressed (assuming active-low),1 when released.
        if (((IOPIN0 >> SW) & 1) == 0)
        {
            // Switch pressed: turn ON LED
            // IOCLR0: GPIO Port 0 Output Clear Register
            //   Writing '1' to bit clears corresponding pin (low)
            IOCLR0 = 1 << LED;
        }
        else
        {
            // Switch released: turn OFF LED
            // IOSET0: GPIO Port 0 Output Set Register
            // Writing '1' to bit sets corresponding pin (high)
            IOSET0 = 1 << LED;
        }
        
        // Optional: small debounce or visible blink delay
        // delay_ms(50);
    }
}

