#include <LPC214x.h>  

// Select lines for two 7-segment displays on P0.16 and P0.17
#define SEL1      16     // P0.16 drives digit 1 enable
#define SEL2      17     // P0.17 drives digit 2 enable

// Base bit for 8-bit segment data bus on P0.8–P0.15
#define SEG_DATA  8      

// Lookup table for common-cathode 7-segment codes 0–9
// Bit pattern: SEG_DATA+0 = a, …, SEG_DATA+6 = g, SEG_DATA+7 = dp(decimal point)
unsigned char seg_lut[] = {
    0xC0, // 0 -> 1100 0000
    0xF9, // 1 -> 1111 1001
    0xA4, // 2 -> 1010 0100
    0xB0, // 3 -> 1011 0000
    0x99, // 4 -> 1001 1001
    0x92, // 5 -> 1001 0010
    0x82, // 6 -> 1000 0010
    0xF8, // 7 -> 1111 1000
    0x80, // 8 -> 1000 0000
    0x90  // 9 -> 1001 0000
};

/* Function prototypes */
void init_2_mux_segs(void);
void disp_2_mux_segs(unsigned int num);
void delay_ms(unsigned int dlyMS);

int main()
{
    unsigned int i;

		init_2_mux_segs();

    while (1)
    {
        // Count from 0 to 9 repeatedly, displaying each for 100 ms
        for (i = 0; i < 10; i++)
        {
            disp_2_mux_segs(i);
            delay_ms(100);
        }
    }
}

/**
 * init_2_mux_segs: Configure GPIO pins for two-digit 7-segment multiplexing
 * - Sets P0.8–P0.15 as outputs for segment data bus
 * - Sets P0.16 and P0.17 as outputs for digit select lines
 * - Ensures both digits are initially disabled
 */
void init_2_mux_segs(void)
{
    // Configure segment data pins P0.8–P0.15 as outputs
    IODIR0 |= (0xFF << SEG_DATA);

    // Configure digit select pins P0.16 (SEL1) and P0.17 (SEL2) as outputs
    IODIR0 |= (1 << SEL1) | (1 << SEL2);

    // Disable both digits by driving select lines low
    IOCLR0 = (1 << SEL1) | (1 << SEL2);
}


/**
 * disp_2_mux_segs: Display a two-digit number (00–99) via multiplexing
 * @param num: Value 0–99 to show
 *
 * Rapidly alternates enabling each digit for persistence of vision.
 * Each digit is lit for ~1 ms, repeated 200× to yield ~200 ms total.
 */
void disp_2_mux_segs(unsigned int num)
{
    unsigned char x;

    // Loop to maintain displayed value for visible duration
    for (x = 0; x < 200; x++)
    {
        // Display tens digit:
        // Mask out previous segment data, set new bits from lookup
        IOPIN0 = (IOPIN0 & ~(0xFF << SEG_DATA)) | (seg_lut[num/10] << SEG_DATA);
        IOSET0 = 1 << SEL1;   // Enable digit 1
        delay_ms(1);          // Short on-time
        IOCLR0 = 1 << SEL1;   // Disable digit 1

        // Display units digit:
        IOPIN0 = (IOPIN0 & ~(0xFF << SEG_DATA)) | (seg_lut[num%10] << SEG_DATA);
        IOSET0 = 1 << SEL2;   // Enable digit 2
        delay_ms(1);          // Short on-time
        IOCLR0 = 1 << SEL2;   // Disable digit 2
    }
}

/**
 * delay_ms: Approximate software delay (blocking)
 * @param dlyMS: Number of milliseconds to delay
 *
 * Assumes 12 MHz peripheral clock: ~12,000 loop iterations ˜ 1ms.
 */
void delay_ms(unsigned int dlyMS)
{
    dlyMS *= 12000;   // Scale for 12 MHz clock
    while (dlyMS--);  // Decrement until zero
}
