/*
This is sample code for interfacing an 8-bit mode HD44780 (or compatible) LCD with an LPC2148 microcontroller.
It covers initialization, basic display commands, displaying text/numbers/floats, and using custom characters via CGRAM.
*/
// Include LPC2148 register and hardware macros
#include <LPC214x.h>

// Define starting bit position for 8-bit LCD data bus on Port 0 (P0.8 - P0.15)
#define LCD_DATA 8

// Define control lines of LCD
#define RS (1<<16) // Register Select pin (P0.16)
                   // RW pin of LCD is assumed to be tied to ground (write-only mode)
#define EN (1<<17) // Enable pin (P0.17)

// Forward declarations for LCD and utility functions
void delay_ms(unsigned int); 
void lcd_command(unsigned char);
void lcd_data(unsigned char);
void lcd_init(void);
void lcd_str(char *);
void lcd_integer(signed int);
void lcd_float(float,char);
void lcd_buildCGRAM(unsigned char *,unsigned char);

// Lookup table for creating custom characters (User-Defined Characters in CGRAM)
unsigned char CGRAM_LUT[] = {
    0x17,0x14,0x14,0x1F,0x05,0x05,0x1D,0x00,   // First character
    0x0E,0x0E,0x15,0x0E,0x0E,0x04,0x0A,0x11    // Second character
};

// Main function - Entry point of the program
int main() 
{    
    lcd_init();  // Initialize LCD module (set up 8-bit interface, clear display, etc.)

    // Store user-defined characters to LCD s CGRAM
    lcd_buildCGRAM(CGRAM_LUT,16);
    
    lcd_command(0x80);           // Set cursor to 1st line, 1st position
    lcd_str("Hello HD44780!");   // Display string on LCD

    lcd_command(0xC0);           // Set cursor to 2nd line, 1st position
    lcd_integer(1234);           // Display integer number
    
    lcd_command(0x94);           // Set cursor to 3rd line, 1st position
    lcd_float(89.34,2);          // Display floating point number with 2 decimals

    lcd_command(0xD4);           // Set cursor to 4th line, 1st position
    lcd_data(0);                 // Display user-defined character 0 from CGRAM
    lcd_data(1);                 // Display user-defined character 1 from CGRAM

    // Infinite loop to keep the program running
    while(1);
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

// Print a floating-point number on the LCD
// f: number, i: number of digits after decimal point
void lcd_float(float f, char i)            
{
    unsigned long int n = f;
    lcd_integer(n);          // Print integer part
    lcd_data('.');           // Print decimal point
    for(; i > 0; i--)        // Print fractional part
    {
        f = f * 10;
        n = f;
        lcd_data(n % 10 + 48); // Extract decimal digit and print
    }
}

// Create custom characters in LCD CGRAM using lookup table
// lut: pointer to CGRAM pattern array, n: number of bytes to write
void lcd_buildCGRAM(unsigned char *lut, unsigned char n)
{
    unsigned char i;
    lcd_command(0x40);         // Set CGRAM address to 0x40 (start)
    for(i = 0; i < n; i++)
        lcd_data(lut[i]);      // Write each byte into CGRAM
}

// Simple delay function (approximate, blocking)
// dlyMS: number of milliseconds to delay
void delay_ms(unsigned int dlyMS) 
{
    dlyMS *= 12000;        // Adjust for 12 MHz system clock
    while(dlyMS--);        // Dummy loop for delay
}
