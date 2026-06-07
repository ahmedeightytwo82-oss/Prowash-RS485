#ifndef WIEGAND_H_
#define WIEGAND_H_



void WIEGAND_Init(void);
bool WIEGAND_Available(void);
uint32_t WIEGAND_GetCode(void);
uint8_t WIEGAND_GetType(void);
bool DoWiegandConversion(void);
uint8_t WIEGAND_GetType(void);
char translateKey(char k);
uint32_t GetCardId(uint32_t *high, uint32_t *low, uint8_t bits);
#endif

