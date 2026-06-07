#ifndef RTC_H_
#define RTC_H_
#include "Config.h"
#define RTC_ADDR 0x68

void TWI_Init(void) ;
void TWI_Start(void) ;
void TWI_Stop(void) ;
void TWI_Write(uint8_t data);
uint8_t TWI_ReadACK(void) ;
uint8_t TWI_ReadNACK(void);
void RTC_Set(const DateTime *dt); 
void RTC_Read(DateTime *dt);




#endif /* RTC_H_ */