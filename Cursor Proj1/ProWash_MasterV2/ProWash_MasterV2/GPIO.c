#include "GPIO.h"

void Config_IO(uint8_t pin, uint8_t state)
{
	//Config_IO(_PF6,OUTPUT);
	//Config_IO(46,OUTPUT);
	volatile uint8_t *ddr;
	volatile uint8_t *port;
	uint8_t bit;
	uint8_t port_index = pin / 8;
	bit = pin % 8;
	switch (port_index)
	{
		case 0:  ddr = &DDRA; port = &PORTA; break;
		case 1:  ddr = &DDRB; port = &PORTB; break;
		case 2:  ddr = &DDRC; port = &PORTC; break;
		case 3:  ddr = &DDRD; port = &PORTD; break;
		case 4:  ddr = &DDRE; port = &PORTE; break;
		case 5:  ddr = &DDRF; port = &PORTF; break;
		case 6:  ddr = &DDRG; port = &PORTG; break;
		case 7:  ddr = &DDRH; port = &PORTH; break;
		case 8:  ddr = &DDRJ; port = &PORTJ; break;
		case 9:  ddr = &DDRK; port = &PORTK; break;
		case 10: ddr = &DDRL; port = &PORTL; break;
		default: return; //out range
	}
	switch (state)
	{
		case OUTPUT			: *ddr |= (1 << bit);  	break;
		case INPUT			: *ddr &= ~(1 << bit); *port &= ~(1 << bit);    break;
		case INPUT_PULLUP	: *ddr &= ~(1 << bit); *port |= (1 << bit); break;
	}
}
void Set_Outpin(uint8_t pin, uint8_t state)
{
	volatile uint8_t *port;
	uint8_t bit;
	uint8_t port_index = pin / 8;
	bit = pin % 8;

	switch (port_index)
	{
		case 0:  port = &PORTA; break;
		case 1:  port = &PORTB; break;
		case 2:  port = &PORTC; break;
		case 3:  port = &PORTD; break;
		case 4:  port = &PORTE; break;
		case 5:  port = &PORTF; break;
		case 6:  port = &PORTG; break;
		case 7:  port = &PORTH; break;
		case 8:  port = &PORTJ; break;
		case 9:  port = &PORTK; break;
		case 10: port = &PORTL; break;
		default: return;
	}

	if (state)
	*port |= (1 << bit);   // HIGH
	else
	*port &= ~(1 << bit);  // LOW
}

uint8_t read_Inputpin(uint8_t pin)
{
	volatile uint8_t *pin_reg;
	uint8_t bit;
	uint8_t port_index = pin / 8;
	bit = pin % 8;

	switch (port_index)
	{
		case 0:  pin_reg = &PINA; break;
		case 1:  pin_reg = &PINB; break;
		case 2:  pin_reg = &PINC; break;
		case 3:  pin_reg = &PIND; break;
		case 4:  pin_reg = &PINE; break;
		case 5:  pin_reg = &PINF; break;
		case 6:  pin_reg = &PING; break;
		case 7:  pin_reg = &PINH; break;
		case 8:  pin_reg = &PINJ; break;
		case 9:  pin_reg = &PINK; break;
		case 10: pin_reg = &PINL; break;
		default: return 0;
	}

	return ((*pin_reg & (1 << bit)) ? 1 : 0);
}
void pulse(uint8_t pin) {
	Set_Outpin(pin, 1);
	Set_Outpin(pin, 0);
}
void Config_OutPins(void)
{
	RS485_DE_DDR |= (1 << RS485_DE_PIN);
	RS485_DE_PORT &= ~(1 << RS485_DE_PIN);// Default: Receive mode (DE = 0)
	// ===== Main Fan =====
	
}

///////////////////////////////////////////////
void ee_write(uint16_t addr, uint8_t data)
{
	eeprom_write_byte((uint8_t*)addr, data);
}
uint8_t ee_read(uint16_t addr)
{
	return eeprom_read_byte((uint8_t*)addr);
}

void ee_write_array(uint16_t startAddr, uint8_t *arr, uint16_t len)
{
	for (uint16_t i = 0; i < len; i++)
	{
		ee_write(startAddr + i, arr[i]);
	}
}
void ee_read_array(uint16_t startAddr, uint8_t *arr, uint16_t len)
{
	for (uint16_t i = 0; i < len; i++)
	{
		arr[i] = ee_read(startAddr + i);
	}
}

void ee_write_array16(uint16_t startAddr, const uint16_t *arr, uint16_t len)
{
	// Convert pointer to byte pointer and write raw bytes
	const uint8_t *p = (const uint8_t*)arr;
	uint32_t bytes = (uint32_t)len * sizeof(uint16_t);

	// Optional bounds check (prevents overflow)
	if ((uint32_t)startAddr + bytes > EEPROM_SIZE_BYTES) return;

	for (uint32_t i = 0; i < bytes; i++)
	{
		ee_write((uint16_t)(startAddr + i), p[i]); // write each byte
	}
}
void ee_read_array16(uint16_t startAddr, uint16_t *arr, uint16_t len)
{
	uint8_t *p = (uint8_t*)arr;
	uint32_t bytes = (uint32_t)len * sizeof(uint16_t);

	// Optional bounds check
	if ((uint32_t)startAddr + bytes > EEPROM_SIZE_BYTES) return;

	for (uint32_t i = 0; i < bytes; i++)
	{
		p[i] = ee_read((uint16_t)(startAddr + i)); // read each byte
	}
}
