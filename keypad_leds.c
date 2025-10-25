// LPC214x series header file
#include <LPC21xx.h>  

/* LED Connections */
//8 active high leds are connected to P0.8 to P0.15
#define LEDS 8

/* Keypad pin connections (Port1 pins) */
// Rows connected to P1.16–P1.19
#define row0 16
#define row1 17
#define row2 18
#define row3 19
// Columns connected to P1.20–P1.23
#define col0 20
#define col1 21
#define col2 22
#define col3 23

// Keypad lookup table mapping [row][col] -> key value
unsigned char keypad_lut[4][4] = {
    { 1,  2,  3,  4},
    { 5,  6,  7,  8},
    { 9, 10, 11, 12},
    {13, 14, 15, 16}
};

/**
 * colscan: Read all column pins and return AND of their states
 * Returns 1 if no key pressed (all columns high), 0 if any column low
 */
unsigned int colscan(void)
{
    // Read each column input bit
    unsigned int c0 = (IOPIN1 >> col0) & 1;
    unsigned int c1 = (IOPIN1 >> col1) & 1;
    unsigned int c2 = (IOPIN1 >> col2) & 1;
    unsigned int c3 = (IOPIN1 >> col3) & 1;
    // If any column is low, a key is pressed
    return (c0 & c1 & c2 & c3);
}

/**
 * initrows: Configure keypad row pins as outputs and clear them
 */
void initrows(void)
{
    // Set P1.16–P1.19 as outputs
    IODIR1 |= (1<<row0) | (1<<row1) | (1<<row2) | (1<<row3);
    // Drive all rows low initially
    IOCLR1  = (1<<row0) | (1<<row1) | (1<<row2) | (1<<row3);
}

/**
 * initcols: Configure keypad column pins as inputs with pull-ups (via external hardware)
 *           and drive them high so that pressed key pulls them low.
 */
void initcols(void)
{
    // Drive P1.20–P1.23 high (enable pull-up/read as inputs)
    IOSET1 = (1<<col0) | (1<<col1) | (1<<col2) | (1<<col3);
}

/**
 * keyscan: Wait for a key press, identify row & column, debounce, and return key value
 * @return 1–16 corresponding to pressed key
 */
unsigned char keyscan(void)
{
    unsigned char row, col;

    initrows();  // Set up rows as output
    initcols();  // Set up columns as input with pull-ups

    // Wait until any key is pressed (column goes low)
    while (colscan() == 1);

    // Identify which row line drives the low column
    // Drive each row low in turn, others high, and test columns

    // Test row 0
    IOCLR1 = 1<<row0;                            // Set only row0 low
    IOSET1 = (1<<row1)|(1<<row2)|(1<<row3);      // Other rows high
    if (colscan() == 0) 
		{ 
			row = 0; 
			goto colcheck; 
		}

    // Test row 1
    IOCLR1 = 1<<row1;
    IOSET1 = (1<<row0)|(1<<row2)|(1<<row3);
    if (colscan() == 0) 
		{ 
			row = 1; 
			goto colcheck; 
		}

    // Test row 2
    IOCLR1 = 1<<row2;
    IOSET1 = (1<<row0)|(1<<row1)|(1<<row3);
    if (colscan() == 0) 
		{ 
			row = 2; 
			goto colcheck; 
		}

    // Test row 3
    IOCLR1 = 1<<row3;
    IOSET1 = (1<<row0)|(1<<row1)|(1<<row2);
    if (colscan() == 0) 
		{ 
			row = 3; 
		}

colcheck:
    // Identify which column is low to determine column index
    if (((IOPIN1 >> col0) & 1) == 0)      
			col = 0;
    else if (((IOPIN1 >> col1) & 1) == 0) 
			col = 1;
    else if (((IOPIN1 >> col2) & 1) == 0) 
			col = 2;
    else                                  
			col = 3;

    // Wait for key release (all columns high) to debounce
    while (colscan() == 0);

    // Return corresponding key value from lookup table
    return keypad_lut[row][col];
}

unsigned char ch;  // Store pressed key value

int main()
{
    // Configure P0.8–P0.15 as outputs for 8 high-active LEDs
    IODIR0 = (0xFF<<LEDS);

    // Main loop: scan keypad and display binary on LEDs
    while (1)
    {
				// Read key press (value 1–16)
        ch = keyscan(); 
				// Output key value in binary on 8 active high LED's			
        IOPIN0 = ((IOPIN0 & ~(0xFF<<LEDS)) | (ch << LEDS));       
    }
}
