
#ifndef UART_H_
#define UART_H_
#include "Config.h"

void UART_Init(uint8_t uartNum, uint32_t baud);

void UART_SendByte(uint8_t uartNum, unsigned char data);
void UART_SendString(uint8_t uartNum, const char *str);  
void printLn(const char *str);
void printIntLn(int value);
void printLongLn(long value);
void printSI_Ln(const char *str ,unsigned int value);
void UART_Sendhex(uint8_t uartNum, uint8_t value);
void UART_SendhexArr(uint8_t uartNum, uint8_t* arr, uint8_t size);
void UART_SendInt(uint8_t uartNum,unsigned int value);
void UART_SendLong(uint8_t uartNum, long value);
void UART_SendDateTime(uint8_t uartNum, const DateTime *dt);
void UART_SendFloat(uint8_t uartNum, float value, uint8_t precision);
unsigned char UART_ReceiveByte(uint8_t uartNum);




#endif /* UART_H_ */