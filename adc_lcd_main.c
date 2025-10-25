// Include LPC2148 register and hardware macros
#include <LPC214x.h>

// -------------------- ADC Configuration Macros --------------------
#define CH0                0x01           // ADC Channel 0 select bit
#define CH1                0x02           // ADC Channel 1 select bit
#define CH2                0x04           // ADC Channel 2 select bit
#define CH3                0x08           // ADC Channel 3 select bit

#define CHANNEL_SEL        CH1            // Default ADC channel to use (P0.28)
#define FOSC               12000000       // Oscillator Frequency = 12 MHz
#define CCLK               (5 * FOSC)     // CPU Clock = 60 MHz (PLL multiplier = 5)
#define PCLK               CCLK/4         // Peripheral Clock = 15 MHz
#define ADCLK              3750000        // Desired ADC Clock (must be <= 4.5 MHz)
#define CLKDIV             (((PCLK/ADCLK)-1)<<8)  // Clock divider setting for AD0CR

#define PDN_BIT            (1<<21)        // Power up ADC peripheral
#define ADC_START_BIT      24             // Start bit position in AD0CR

// -------------------- ADC Result Macros --------------------
#define DONE_BIT           31             // Bit indicating ADC conversion complete

// -------------------- Function Declarations --------------------
void Init_ADC(void);                     // Initialize ADC channel and settings
float Read_ADC(unsigned char);          // Perform ADC conversion and return voltage

// -------------------- LCD Interface Configuration --------------------
#define LCD_DATA 8                       // LCD data bus starting at P0.8 (8-bit mode)
#define RS (1<<16)                       // Register Select pin (P0.16)
#define EN (1<<17)                       // Enable pin (P0.17)

// -------------------- LCD Utility Function Prototypes --------------------
void delay_ms(unsigned int); 
void lcd_command(unsigned char);
void lcd_data(unsigned char);
void lcd_init(void);
void lcd_str(char *);
void lcd_integer(signed int);
void lcd_float(float, char);

// -------------------- Main Function --------------------
int main() 
{ 
	float adc_res=0.0;

	lcd_init();     // Initialize LCD in 8-bit, 2-line mode
	Init_ADC();     // Configure ADC settings (P0.28 as input, power-up, set CLK)

	while(1)
	{
		lcd_command(0x80);         // Set LCD cursor to first row, first column
		lcd_str("CH1 Reading: ");  // Display static label
		
		lcd_command(0xC0);         // Move cursor to second row
		adc_res = Read_ADC(CH1);  // Read voltage from ADC channel 1 (P0.28)
		lcd_float(adc_res,3);     // Display ADC result as float with 3 decimals
		lcd_str(" V");            // Append "V" for voltage unit
		delay_ms(1000);           // Delay for readability (1 second)
	}
}

// -------------------- LCD Initialization --------------------
void lcd_init(void) 
{
	PINSEL0 = 0x00000000;             // Set P0.8 - P0.17 as GPIO
	IODIR0 |= 0xFF << LCD_DATA;       // Configure P0.8 to P0.15 as output (LCD data)
	IODIR0 |= RS | EN;                // Configure control pins as output
	delay_ms(16);                     // Wait for LCD to stabilize

	// LCD 8-bit mode initialization sequence
	lcd_command(0x30); 
	delay_ms(6);
	lcd_command(0x30); 
	delay_ms(1);
	lcd_command(0x30); 
	delay_ms(1);
	lcd_command(0x38);               // Function set: 8-bit, 2 lines, 5x7 font
	lcd_command(0x10);               // Cursor move direction
	lcd_command(0x01);               // Clear display
	lcd_command(0x06);               // Entry mode
	lcd_command(0x0F);               // Display ON, cursor ON, blink ON
}

// -------------------- LCD Command Transmission --------------------
void lcd_command(unsigned char command) 
{
	IOCLR0 = RS;                        // RS = 0 for command mode
	IOCLR0 = (0xFF << LCD_DATA);        // Clear data lines
	IOSET0 = (command << LCD_DATA);     // Put command on data lines
	IOSET0 = EN; 
	delay_ms(1);           // Latch command
	IOCLR0 = EN; 
	delay_ms(2);           // Finish write
}

// -------------------- LCD Data Transmission --------------------
void lcd_data(unsigned char data) 
{
	IOSET0 = RS;                        // RS = 1 for data mode
	IOCLR0 = (0xFF << LCD_DATA);        // Clear data lines
	IOSET0 = (data << LCD_DATA);        // Put data on data lines
	IOSET0 = EN; 
	delay_ms(1);           // Latch data
	IOCLR0 = EN; 
	delay_ms(2);           // Finish write
}

// -------------------- Display String on LCD --------------------
void lcd_str(char *p)
{
	while(*p)
		lcd_data(*p++);               // Print each character
}

// -------------------- Display Integer on LCD --------------------
void lcd_integer(signed int n)
{
	char a[10], i = 0;
	if(n < 0)
	{
		lcd_data('-');
		n = -n;
	}
	do {
		a[i++] = n % 10 + '0';
		n = n / 10;
	} while(n);

	while(i--)
		lcd_data(a[i]);
}

// -------------------- Display Float on LCD --------------------
void lcd_float(float f, char i)
{
	unsigned long int n = f;
	lcd_integer(n);                 // Print integer part
	lcd_data('.');                  // Decimal point
	for(; i > 0; i--)
	{
		f = f * 10;
		n = f;
		lcd_data(n % 10 + '0');    // Extract each decimal digit
	}
}

// -------------------- Millisecond Delay (approximate) --------------------
void delay_ms(unsigned int dlyMS) 
{
	dlyMS *= 12000;               // Based on 12 MHz clock
	while(dlyMS--);
}

// -------------------- Microsecond Delay (approximate) --------------------
void delay_us(unsigned int dlyUS) 
{
	dlyUS *= 12;                  // Based on 12 MHz clock
	while(dlyUS--);
}

// -------------------- ADC Initialization --------------------
void Init_ADC(void)
{
	PINSEL1 |= (0x01<<24);         // Set P0.28 as AD0.1 input (CH1)
	AD0CR = PDN_BIT | CLKDIV | CHANNEL_SEL;  // Enable ADC, select channel and clock
}

// -------------------- Read ADC and Return Analog Voltage --------------------
float Read_ADC(unsigned char chNo)
{
	unsigned int adcVal = 0;
	float eAR;
	
	AD0CR |= chNo;                       // Select channel
	AD0CR |= (1 << ADC_START_BIT);      // Start conversion
	delay_us(3);                        // Wait for acquisition
	while(((AD0GDR >> DONE_BIT) & 1) == 0); // Wait for conversion complete
	
	AD0CR &= ~(1 << ADC_START_BIT);     // Stop conversion
	adcVal = (AD0GDR >> 6) & 0x3FF;     // Extract 10-bit result (bits 15:6)
	eAR = ((adcVal * 3.3) / 1023);      // Convert digital value to voltage (0-3.3V)
	return eAR;
}
