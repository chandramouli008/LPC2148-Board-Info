// Include header file for LPC2148 microcontroller register definitions
#include <LPC214x.H>  

// === UART Pin Configuration Defines ===
#define TXD1_EN   1<<16 // Enable bit for TXD1 on P0.8
#define RXD1_EN   1<<18 // Enable bit for RXD1 on P0.9

/*
   UART1 Baud Rate Formula:
   BAUD RATE = PCLK / (16 * DIVISOR)
   DIVISOR = (U1DLM * 256) + U1DLL
*/

// === Clock Frequency Definitions ===
#define FOSC      12000000          // Oscillator frequency = 12 MHz
#define CCLK  	  (5 * FOSC)        // CPU Clock = 5 x FOSC = 60 MHz
#define PCLK  	  (CCLK / 4)        // Peripheral Clock = CCLK / 4 = 15 MHz
#define BAUD  	  9600              // Desired baud rate for UART1
#define DIVISOR   (PCLK / (16 * BAUD))  // UART divisor calculation

// === UART Line Control Register Bit Definitions ===
#define DLAB_BIT 7   // Divisor Latch Access Bit - must be set to access DLL/DLM

// === UART Line Status Register Bit Definitions ===
#define RDR_BIT  0   // Receiver Data Ready bit
#define THRE_BIT 5   // Transmit Holding Register Empty bit
#define TEMT_BIT 6   // Transmitter Empty bit

// === Function Prototypes ===
void Init_UART1(void);
void UART1_Tx_char(unsigned char);
unsigned char UART1_Rx_char(void);
void UART1_Tx_str(char *);
void UART1_Tx_int(signed int);
void UART1_Tx_float(float, char);

// === Main Function: GPT Entry Point ===
int main()
{
	unsigned char ch;

	Init_UART1();  // Initialize UART1 for serial communication

	while(1)
	{
		// Prompt the user to send a character
		UART1_Tx_str("Waiting for Character\r\n");

		// Wait to receive a character from serial port
		ch = UART1_Rx_char();

		// Echo received character back to user
		UART1_Tx_str("Received character is : ");
		UART1_Tx_char(ch);
		UART1_Tx_str("\r\n");
	}
}

// === UART1 Initialization Function ===
void Init_UART1(void)
{
	// Configure P0.0 and P0.1 for UART1 (TXD0 and RXD0 functions)
	PINSEL0 |= TXD1_EN | RXD1_EN;

	// Set UART line control for:
	// 8 data bits, 1 stop bit, no parity, DLAB = 1 (to access DLL/DLM)
	U1LCR = 0x83;

	// Set baud rate by writing to DLL and DLM
	U1DLL = DIVISOR;        // Lower byte of divisor
	U1DLM = DIVISOR >> 8;   // Upper byte of divisor

	// Clear DLAB to lock the divisor and start UART communication
	U1LCR &= ~(1 << DLAB_BIT);
}

/**
 * UART1_Tx_char: Transmit one character over UART1
 * @param dat: ASCII character to send
 */
void UART1_Tx_char(unsigned char dat)
{
	U1THR = dat;  // Load data into UART Transmit Holding Register

	// Wait until Transmit Holding and Shift Registers are empty
	while (((U1LSR >> TEMT_BIT) & 1) == 0);
}

/**
 * UART1_Rx_char: Receive one character from UART1 (blocking)
 * @return Received ASCII character
 */
unsigned char UART1_Rx_char(void)
{
	// Wait until data is available in the Receiver Buffer Register
	while (((U1LSR >> RDR_BIT) & 1) == 0);
	return U1RBR;  // Return the received character
}


/**
 * UART1_Tx_str: Transmit a null-terminated string over UART1
 * @param p: Pointer to string
 */
void UART1_Tx_str(char *p)
{
	while (*p)
		UART1_Tx_char(*p++);  // Send each character until null terminator
}

/**
 * UART1_Tx_int: Transmit a signed integer as ASCII digits
 * @param n: Integer to send
 */
void UART1_Tx_int(signed int n)
{
	char a[10], i = 0;

	if (n < 0)  // Handle negative numbers
	{
		UART1_Tx_char('-');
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
		UART1_Tx_char(a[i - 1]);
}

/**
 * UART1_Tx_float: Transmit a floating-point number
 * @param f: Floating-point value
 * @param dec: Number of decimal digits to transmit
 */
void UART1_Tx_float(float f, char i)
{
	unsigned long int n = f;  // Extract integer part
	UART1_Tx_int(n);          // Send integer part
	UART1_Tx_char('.');       // Send decimal point

	for (; i > 0; i--)
	{
		f = f * 10;           // Shift next digit to integer part
		n = f;
		UART1_Tx_char(n % 10 + '0');  // Send each digit
	}
}
