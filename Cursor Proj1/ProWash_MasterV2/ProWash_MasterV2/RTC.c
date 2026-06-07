#include "RTC.h"
/* ----------- I2C Functions ----------- */
void TWI_Init(void) {
	TWSR = 0x00;
	TWBR = 72;           // 100kHz @16MHz
}
void TWI_Start(void) {
	TWCR = (1<<TWINT)|(1<<TWSTA)|(1<<TWEN);
	while (!(TWCR & (1<<TWINT)));
}
void TWI_Stop(void) {
	TWCR = (1<<TWINT)|(1<<TWEN)|(1<<TWSTO);
}
void TWI_Write(uint8_t data) {
	TWDR = data;
	TWCR = (1<<TWINT)|(1<<TWEN);
	while (!(TWCR & (1<<TWINT)));
}
uint8_t TWI_ReadACK(void) {
	TWCR = (1<<TWINT)|(1<<TWEN)|(1<<TWEA);
	while (!(TWCR & (1<<TWINT)));
	return TWDR;
}
uint8_t TWI_ReadNACK(void) {
	TWCR = (1<<TWINT)|(1<<TWEN);
	while (!(TWCR & (1<<TWINT)));
	return TWDR;
}
void RTC_Set(const DateTime *dt)
{
	TWI_Start();
	TWI_Write((RTC_ADDR<<1) | 0);    // write mode
	TWI_Write(0x00);                 // start at register 0

	TWI_Write(dec2bcd(dt->sec));
	TWI_Write(dec2bcd(dt->min));
	TWI_Write(dec2bcd(dt->hour));
	TWI_Write(dec2bcd(1));           // day-of-week (not used)
	TWI_Write(dec2bcd(dt->day));
	TWI_Write(dec2bcd(dt->month));
	TWI_Write(dec2bcd(dt->year));    // stored as 0..99 (your struct = years since 2025)

	TWI_Stop();
}
void RTC_Read(DateTime *dt)
{
	TWI_Start();
	TWI_Write((RTC_ADDR<<1) | 0);
	TWI_Write(0x00);                 // pointer

	TWI_Start();                     // repeated start
	TWI_Write((RTC_ADDR<<1) | 1);    // read mode

	dt->sec   = bcd2dec(TWI_ReadACK());
	dt->min   = bcd2dec(TWI_ReadACK());
	dt->hour  = bcd2dec(TWI_ReadACK());
	TWI_ReadACK();                   // skip day-of-week
	dt->day   = bcd2dec(TWI_ReadACK());
	dt->month = bcd2dec(TWI_ReadACK());
	dt->year  = bcd2dec(TWI_ReadNACK());

	TWI_Stop();
}
