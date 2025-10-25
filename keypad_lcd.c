// LPC214x series header file
#include <LPC21xx.h>  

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

// Define starting bit position for 8-bit LCD data bus on Port 0 (P0.8 - P0.15)
#define LCD_DATA 8

// Define control lines of LCD
#define RS (1<<16) // Register Select pin (P0.16)
                   // RW pin of LCD is assumed to be tied to ground (write-only mode)
#define EN (1<<17) // Enable pin (P0.17)

// Forward declarations for LCD, KEYPAD and utility functions
//LCD
void lcd_command(unsigned char);
void lcd_data(unsigned char);
void lcd_init(void);
void lcd_str(char *);
void lcd_integer(signed int);
//KEYPAD
unsigned int colscan(void);
void initrows(void);
void initcols(void);
unsigned char keyscan(void);
//utility
void delay_ms(unsigned int);

unsigned char ch;  // Store pressed key value

int main()
{
		// Initialize LCD module (set up 8-bit interface, clear display, etc.)
		lcd_init();  

    // Main loop: scan keypad and display binary on LEDs
    while (1)
    {
				// Read key press (value 1–16)
        ch = keyscan(); 
				// Output key value on LCD
				lcd_command(0x01);
				lcd_integer(ch);        
    }
}


// Initialize the LCD in 8-bit mode, 2-line display, 5x7 font, display ON, etc.
void lcd_init(void) 
{
    PINSEL0 = 0x00000000;          // Set P0.8 - P0.17 as GPIO (disable alternate functions)
    IODIR0 |= 0xFF << LCD_DATA;    // Set P0.8 - P0.15 as outputs for LCD data bus
    IODIR0 |= RS;                  // Set P0.16 (RS) as output
    IODIR0 |= EN;                  // Set P0.17 (EN) as output
    delay_ms(16);                  // Wait for LCD power-on stabilization

    // LCD initialization sequence (as per HD44780 datasheet)
    lcd_command(0x30);
    delay_ms(6);
    lcd_command(0x30);
    delay_ms(1);
    lcd_command(0x30);
    delay_ms(1);
    lcd_command(0x38); // 8-bit, 2 lines, 5x7 font
    lcd_command(0x10); // Display OFF
    lcd_command(0x01); // Clear display
    lcd_command(0x06); // Entry mode: increment cursor, no display shift
    lcd_command(0x0F); // Display ON, cursor ON, cursor blink ON
}

// Send command byte to LCD (RS = 0)
void lcd_command(unsigned char command) 
{
    IOCLR0 = RS;                       // RS = 0 for command
    IOCLR0 = (0xFF << LCD_DATA);       // Clear data bus bits (P0.8 - P0.15)
    IOSET0 = (command << LCD_DATA);    // Place command on data bus bits
    IOSET0 = EN;                       // EN = 1: Latch data
    delay_ms(1);                       // Short delay
    IOCLR0 = EN;                       // EN = 0: Complete transaction
    delay_ms(2);                       // Wait for command execution
}

// Send data byte to LCD (RS = 1)
void lcd_data(unsigned char data) 
{
    IOSET0 = RS;                       // RS = 1 for data
    IOCLR0 = (0xFF << LCD_DATA);       // Clear data bus bits
    IOSET0 = (data << LCD_DATA);       // Place data on bus
    IOSET0 = EN;                       // EN = 1: Latch data
    delay_ms(1);                       // Short delay
    IOCLR0 = EN;                       // EN = 0: Complete transaction
    delay_ms(2);                       // Wait for data execution
}

// Print a null-terminated string on the LCD
void lcd_str(char *p)
{
    while(*p)            // Iterate over each character
        lcd_data(*p++);  // Send character to LCD as data
}

// Print a signed integer on the LCD
void lcd_integer(signed int n)
{
    char a[10], i = 0;
    if(n < 0)            // Handle negative numbers
    {
        lcd_data('-');
        n = -n;
    }
    do                   // Extract digits and store in array
    {
        a[i++] = n % 10 + 48;    // Convert digit to ASCII
        n = n / 10;
    } while(n);

    for(; i > 0; i--)    // Print digits in correct order
        lcd_data(a[i-1]);
}

// Simple delay function (approximate, blocking)
// dlyMS: number of milliseconds to delay
void delay_ms(unsigned int dlyMS) 
{
    dlyMS *= 12000;        // Adjust for 12 MHz system clock
    while(dlyMS--);        // Dummy loop for delay
}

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

