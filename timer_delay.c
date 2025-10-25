/* Demonstrating Timer0 for precise time delays on LPC2148 */
// LPC214x series register definitions
#include <LPC21xx.h>  

/* T0TCR (Timer0 Control Register) bits */
#define TIMER0_ENABLE             0x01  // Enable timer counter
#define TIMER0_RST                0x02  // Reset timer counter and prescale

/* T0MCR (Timer0 Match Control Register) bits */
#define TIMER0_RST_ON_MR0         0x02  // Reset on match channel 0
#define TIMER0_STOP_ON_MR0        0x04  // Stop on match channel 0

/* T0CTCR (Timer0 Count Control Register) bits */
// Not used for delays, reserved for capture/count mode
#define TIMER0_COUNTERMODE_SELECT 0x02  

/**
 * InitTimer0: Configure Timer0 for match-driven delays
 * - Resets the timer counter (T0TC) and prescale (T0PR)
 * - Disables auto-reset and auto-stop by default
 * - User functions will set match and prescale as needed
 */
void InitTimer0(void)
{
    T0TCR = TIMER0_RST;            // Reset Timer0: T0TC = 0, T0PR = 0
    T0MCR = TIMER0_STOP_ON_MR0;    // Stop timer when MR0 match occurs
}

/**
 * tdelay_us: Generate microsecond delay using Timer0
 * @param microseconds: Number of microseconds to delay
 *
 * Sets MR0 = microseconds, configures prescaler so T0TC increments every 1탎,
 * starts timer, and waits until T0TC == MR0.
 */
void tdelay_us(unsigned int microseconds)
{
    T0MR0 = microseconds;        // Match value = desired 탎 delay
    T0PR  = 15 - 1;              // PCLK = 15MHz ? Prescale = 15 ? 1탎 per T0TC tick
    T0TC  = 0;                   // Clear timer counter
    T0TCR = TIMER0_ENABLE;       // Start Timer0
    while (T0TC != T0MR0);       // Wait until match
    T0TCR = TIMER0_RST;          // Reset timer for next use
}

/**
 * tdelay_ms: Generate millisecond delay using Timer0
 * @param milliseconds: Number of milliseconds to delay
 *
 * Sets MR0 = milliseconds, prescaler so T0TC increments every 1ms,
 * starts timer, and waits until T0TC == MR0.
 */
void tdelay_ms(unsigned int milliseconds)
{
    T0MR0 = milliseconds;        // Match value = desired ms delay
    T0PR  = 15000 - 1;           // 15MHz/15000 = 1kHz ? 1ms per T0TC tick
    T0TC  = 0;                   // Clear timer counter
    T0TCR = TIMER0_ENABLE;       // Start Timer0
    while (T0TC != T0MR0);       // Wait until match
    T0TCR = TIMER0_RST;          // Reset timer for next use
}

/**
 * tdelay_s: Generate second delay using Timer0
 * @param seconds: Number of seconds to delay
 *
 * Sets MR1 = seconds, prescaler so T0TC increments every 1s,
 * starts timer, and waits until T0TC == MR1.
 */
void tdelay_s(unsigned int seconds)
{
    T0MR1 = seconds;             // Match value on channel 1 = seconds
    T0PR  = 15000000 - 1;        // 15MHz/15,000,000 = 1Hz ? 1s per T0TC tick
    T0TC  = 0;                   // Clear timer counter
    T0TCR = TIMER0_ENABLE;       // Start Timer0
    while (T0TC != T0MR1);       // Wait until match on MR1
    T0TCR = TIMER0_RST;          // Reset timer for next use
}

/**
 * main: Demonstrate Timer0 delays
 * - Calls InitTimer0 to configure timer
 * - Generates 1탎, 1ms, and 1s delays in sequence
 */
int main()
{
    InitTimer0();      // Initialize Timer0 registers
    tdelay_us(1);      // Delay ~1 microsecond
    tdelay_ms(1);      // Delay ~1 millisecond
    tdelay_s(1);       // Delay ~1 second

    while (1);         // Loop forever
}
