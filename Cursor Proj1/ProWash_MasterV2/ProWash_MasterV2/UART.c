
#include "UART.h"
void UART_Init(uint8_t uartNum, uint32_t baud)
{
	uint16_t ubrr = (F_CPU / 8 / baud) - 1; 
	switch(uartNum)
	{
		case 0:
		UCSR0A = (1 << U2X0);   // ? Double speed mode
		UBRR0H = (ubrr >> 8);
		UBRR0L = ubrr;
		UCSR0B = (1 << RXEN0) | (1 << TXEN0);
		UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
		break;

		case 1:
		UCSR1A = (1 << U2X1);
		UBRR1H = (ubrr >> 8);
		UBRR1L = ubrr;
		UCSR1B = (1 << RXEN1) | (1 << TXEN1);
		UCSR1C = (1 << UCSZ11) | (1 << UCSZ10);
		break;

		case 2:
		UCSR2A = (1 << U2X2);
		UBRR2H = (ubrr >> 8);
		UBRR2L = ubrr;
		UCSR2B = (1 << RXEN2) | (1 << TXEN2);
		UCSR2C = (1 << UCSZ21) | (1 << UCSZ20);
		break;

		case 3:
		UCSR3A = (1 << U2X3);
		UBRR3H = (ubrr >> 8);
		UBRR3L = ubrr;
		UCSR3B = (1 << RXEN3) | (1 << TXEN3);
		UCSR3C = (1 << UCSZ31) | (1 << UCSZ30);
		break;
	}
}
void UART_SendByte(uint8_t uartNum, unsigned char data)
{
	switch(uartNum)
	{
		case 0: while(!(UCSR0A & (1 << UDRE0))); UDR0 = data; break;
		case 1: while(!(UCSR1A & (1 << UDRE1))); UDR1 = data; break;
		case 2: while(!(UCSR2A & (1 << UDRE2))); UDR2 = data; break;
		case 3: while(!(UCSR3A & (1 << UDRE3))); UDR3 = data; break;
	}
}
void UART_SendString(uint8_t uartNum, const char *str)
{
	while(*str)
	{
		UART_SendByte(uartNum, *str++);
	}
}
void printLn(const char *str){
	UART_SendString(0,str);
	UART_SendString(0,"\n");
}
void printIntLn(int value){
	UART_SendInt(0,value);
	UART_SendString(0,"\n");
}
void printLongLn(long value){
	char buffer[15];        // enough for -2147483648
	ltoa(value, buffer, 10); // convert long to string (base 10)
	UART_SendString(0, buffer);
	UART_SendString(0,"\n");
}
void printSI_Ln(const char *str ,unsigned int value){
	UART_SendString(0,str);
	UART_SendInt(0,value);
	UART_SendString(0,"\n");
}

void UART_Sendhex(uint8_t uartNum, uint8_t value)
{
	uint8_t n1 ,n2;
	n1=value/16;
	n2=value%16;
	if(n1<10)	UART_SendByte(uartNum, '0'+n1);
	else		UART_SendByte(uartNum, 'A'+n1-10);
	if(n2<10)	UART_SendByte(uartNum, '0'+n2);
	else		UART_SendByte(uartNum, 'A'+n2-10);
	
}
void UART_SendhexArr(uint8_t uartNum, uint8_t* arr, uint8_t size)
{
	for(int i=0;i<size;i++){
		UART_Sendhex(uartNum,arr[i]);
		UART_SendByte(uartNum,' ');
	}
	UART_SendByte(uartNum,0xD);
	UART_SendByte(uartNum,0xA);
	
}
void UART_SendInt(uint8_t uartNum,unsigned int value)
{
	char buffer[10];
	utoa(value, buffer, 10);
	UART_SendString(uartNum, buffer);
}
void UART_SendLong(uint8_t uartNum, long value)
{
	char buffer[15];        // enough for -2147483648
	ltoa(value, buffer, 10); // convert long to string (base 10)
	UART_SendString(uartNum, buffer);
}
void UART_SendDateTime(uint8_t uartNum, const DateTime *dt)
{
	char txt[21];
	DateToString(dt, txt);
	UART_SendString(uartNum, txt);
}
void UART_SendFloat(uint8_t uartNum, float value, uint8_t precision)
{
	char buffer[20];
	dtostrf(value, 0, precision, buffer);
	UART_SendString(uartNum, buffer);
}
unsigned char UART_ReceiveByte(uint8_t uartNum)
{
	switch(uartNum)
	{
		case 0: while(!(UCSR0A & (1 << RXC0))); return UDR0;
		case 1: while(!(UCSR1A & (1 << RXC1))); return UDR1;
		case 2: while(!(UCSR2A & (1 << RXC2))); return UDR2;
		case 3: while(!(UCSR3A & (1 << RXC3))); return UDR3;
	}
	return 0;
}

void read_RS485(){
	
}




