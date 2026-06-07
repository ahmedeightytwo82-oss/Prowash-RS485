#include "Config.h"


volatile uint32_t cardTempHigh = 0;
volatile uint32_t cardTemp = 0;
volatile uint32_t lastWiegand = 0;
volatile uint8_t  bitCount = 0;

static uint32_t code = 0;
static uint8_t wiegandType = 0;



/* ================= D0 / D1 ISR ================= */
ISR(INT5_vect)   // D0
{
	bitCount++;
	if (bitCount > 31) {
		cardTempHigh |= ((cardTemp & 0x80000000) >> 31);
		cardTempHigh <<= 1;
		cardTemp <<= 1;
		} else {
		cardTemp <<= 1;
	}
	lastWiegand = millis();
}
ISR(INT4_vect)   // D1
{
	bitCount++;
	if (bitCount > 31) {
		cardTempHigh |= ((cardTemp & 0x80000000) >> 31);
		cardTempHigh <<= 1;
		cardTemp |= 1;
		cardTemp <<= 1;
		} else {
		cardTemp |= 1;
		cardTemp <<= 1;
	}
	lastWiegand = millis();
}
uint32_t GetCardId(uint32_t *high, uint32_t *low, uint8_t bits)
{
	if (bits == 26) return (*low & 0x1FFFFFE) >> 1;
	if (bits == 24) return (*low & 0x7FFFFE) >> 1;

	if (bits == 34) {
		*high &= 0x03;
		*high <<= 30;
		*low >>= 1;
		return *high | *low;
	}

	if (bits == 32)
	return (*low & 0x7FFFFFFE) >> 1;

	return *low;
}
char translateKey(char k)
{
	if (k == 0x0B) return 0x0D; // ENTER
	if (k == 0x0A) return 0x1B; // ESC
	return k;
}

bool DoWiegandConversion(void)
{
	uint32_t now = millis();

	if ((now - lastWiegand) > 25) {
		if (bitCount == 4 || bitCount == 8 ||
		bitCount == 24 || bitCount == 26 ||
		bitCount == 32 || bitCount == 34) {

			cardTemp >>= 1;
			if (bitCount > 32) cardTempHigh >>= 1;

			if (bitCount == 8) {
				uint8_t highNib = (cardTemp >> 4) & 0x0F;
				uint8_t lowNib  = cardTemp & 0x0F;

				bitCount = 0;
				cardTemp = 0;
				cardTempHigh = 0;

				if (lowNib == (~highNib & 0x0F)) {
					code = translateKey(lowNib);
					wiegandType = 8;
					return true;
				}
				return false;
			}

			if (bitCount == 4) {
				code = translateKey(cardTemp & 0x0F);
				wiegandType = 4;
				} else {
				code = GetCardId((uint32_t*)&cardTempHigh,
				(uint32_t*)&cardTemp,
				bitCount);
				wiegandType = bitCount;
			}

			bitCount = 0;
			cardTemp = 0;
			cardTempHigh = 0;
			return true;
		}

		bitCount = 0;
		cardTemp = 0;
		cardTempHigh = 0;
	}
	return false;
}
void WIEGAND_Init(void)
{
	/* D0 = INT5 , D1 = INT4 */
	DDRE &= ~((1<<PE4) | (1<<PE5));  

	EICRB |= (1<<ISC51) | (1<<ISC41);   // Falling edge
	EIMSK |= (1<<INT5) | (1<<INT4);

	/* TIMER0 1ms */
	TCCR0A = (1<<WGM01);
	OCR0A  = 249;
	TCCR0B = (1<<CS01) | (1<<CS00);
	TIMSK0 = (1<<OCIE0A);

	sei();
}

bool WIEGAND_Available(void)
{
	bool ret;
	cli();
	ret = DoWiegandConversion();
	sei();
	return ret;
}

uint32_t WIEGAND_GetCode(void)
{
	return code;
}
uint8_t WIEGAND_GetType(void)
{
	return wiegandType;
}
