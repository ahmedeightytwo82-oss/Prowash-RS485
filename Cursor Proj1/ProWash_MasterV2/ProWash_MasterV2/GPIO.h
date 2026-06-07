
#ifndef GPIO_H_
#define GPIO_H_
#include "Config.h"
#define EEPROM_SIZE_BYTES 4096U  // ATmega2560 internal EEPROM size

void Config_IO(uint8_t pin, uint8_t state);
void Set_Outpin(uint8_t pin, uint8_t state);
uint8_t read_Inputpin(uint8_t pin);
void pulse(uint8_t pin);
void Config_OutPins(void);
void ee_write(uint16_t addr, uint8_t data);
uint8_t ee_read(uint16_t addr);
void ee_write_array(uint16_t startAddr, uint8_t *arr, uint16_t len);
void ee_read_array(uint16_t startAddr, uint8_t *arr, uint16_t len);
void ee_write_array16(uint16_t startAddr, const uint16_t *arr, uint16_t len);
void ee_read_array16(uint16_t startAddr, uint16_t *arr, uint16_t len);




#endif /* GPIO_H_ */