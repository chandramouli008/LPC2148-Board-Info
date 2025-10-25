// Include header file for LPC2148 microcontroller register definitions
#include <LPC214x.H>  

// === UART Pin Configuration Defines ===
#define TXD0_EN   1<<0  // Enable bit for TXD0 on P0.0
#define RXD0_EN   1<<2  // Enable bit for RXD0 on P0.1

/*
   UART0 Baud Rate Formula:
   BAUD RATE = PCLK / (16 * DIVISOR)
   DIVISOR = (U0DLM * 256) + U0DLL
*/

// === Clock Frequency Definitions ===
#define FOSC      12000000          // Oscillator frequency = 12 MHz
#define CCLK  	  (5 * FOSC)        // CPU Clock = 5 x FOSC = 60 MHz
#define PCLK  	  (CCLK / 4)        // Peripheral Clock = CCLK / 4 = 15 MHz
#define BAUD  	  9600              // Desired baud rate for UART0
#define DIVISOR   (PCLK / (16 * BAUD))  // UART divisor calculation

// === UART Line Control Register Bit Definitions ===
#define DLAB_BIT 7   // Divisor Latch Access Bit - must be set to access DLL/DLM

// === UART Line Status Register Bit Definitions ===
#define RDR_BIT  0   // Receiver Data Ready bit
#define THRE_BIT 5   // Transmit Holding Register Empty bit
#define TEMT_BIT 6   // Transmitter Empty bit

// === Function Prototypes ===
void Init_UART0(void);
void UART0_Tx_char(unsigned char);
unsigned char UART0_Rx_char(void);
void UART0_Tx_str(char *);
void UART0_Tx_int(signed int);
void UART0_Tx_float(float, char);

// === Main Function: GPT Entry Point ===
int main()
{
	unsigned char ch;

	Init_UART0();  // Initialize UART0 for serial communication

	while(1)
	{
		// Prompt the user to send a character
		UART0_Tx_str("Waiting for Character\r\n");

		// Wait to receive a character from serial port
		ch = UART0_Rx_char();

		// Echo received character back to user
		UART0_Tx_str("Received character is : ");
		UART0_Tx_char(ch);
		UART0_Tx_str("\r\n");
	}
}

// === UART0 Initialization Function ===
void Init_UART0(void)
{
	// Configure P0.0 and P0.1 for UART0 (TXD0 and RXD0 functions)
	PINSEL0 |= TXD0_EN | RXD0_EN;

	// Set UART line control for:
	// 8 data bits, 1 stop bit, no parity, DLAB = 1 (to access DLL/DLM)
	U0LCR = 0x83;

	// Set baud rate by writing to DLL and DLM
	U0DLL = DIVISOR;        // Lower byte of divisor
	U0DLM = DIVISOR >> 8;   // Upper byte of divisor

	// Clear DLAB to lock the divisor and start UART communication
	U0LCR &= ~(1 << DLAB_BIT);
}

/**
 * UART0_Tx_char: Transmit one character over UART0
 * @param dat: ASCII character to send
 */
void UART0_Tx_char(unsigned char dat)
{
	U0THR = dat;  // Load data into UART Transmit Holding Register

	// Wait until Transmit Holding and Shift Registers are empty
	while (((U0LSR >> TEMT_BIT) & 1) == 0);
}

/**
 * UART0_Rx_char: Receive one character from UART0 (blocking)
 * @return Received ASCII character
 */
unsigned char UART0_Rx_char(void)
{
	// Wait until data is available in the Receiver Buffer Register
	while (((U0LSR >> RDR_BIT) & 1) == 0);
	return U0RBR;  // Return the received character
}


/**
 * UART0_Tx_str: Transmit a null-terminated string over UART0
 * @param p: Pointer to string
 */
void UART0_Tx_str(char *p)
{
	while (*p)
		UART0_Tx_char(*p++);  // Send each character until null terminator
}

/**
 * UART0_Tx_int: Transmit a signed integer as ASCII digits
 * @param n: Integer to send
 */
void UART0_Tx_int(signed int n)
{
	char a[10], i = 0;

	if (n < 0)  // Handle negative numbers
	{
		UART0_Tx_char('-');
		n = -n;
	}

	// Convert number to string (reverse order)
	do
	{
		a[i++] = n % 10 + '0';
		n = n / 10;
	} while (n);

	// Transmit digits in correct order
	for (; i > 0; i--)
		UART0_Tx_char(a[i - 1]);
}

/**
 * UART0_Tx_float: Transmit a floating-point number
 * @param f: Floating-point value
 * @param dec: Number of decimal digits to transmit
 */
void UART0_Tx_float(float f, char i)
{
	unsigned long int n = f;  // Extract integer part
	UART0_Tx_int(n);          // Send integer part
	UART0_Tx_char('.');       // Send decimal point

	for (; i > 0; i--)
	{
		f = f * 10;           // Shift next digit to integer part
		n = f;
		UART0_Tx_char(n % 10 + '0');  // Send each digit
	}
}
