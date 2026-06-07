#include "DWIN_Driver.h"
#include <string.h>
#include <stdlib.h>

/* ===================== GLOBALS ===================== */

DWIN_Frame_t DWIN;

volatile uint8_t dwin_rx_buffer[DWIN_RX_BUFFER_SIZE];
volatile uint8_t dwin_rx_head = 0;
volatile uint8_t dwin_rx_tail = 0;

/* ===================== LOW LEVEL ===================== */



void DWIN_SendBuffer(const uint8_t *buf, uint8_t len)
{
	for(uint8_t i = 0; i < len; i++)
		DWIN_Write(buf[i]);
}

/* ===================== RING BUFFER ===================== */

static inline void dwin_push(uint8_t data)
{
	uint8_t next = (dwin_rx_head + 1) % DWIN_RX_BUFFER_SIZE;

	if(next != dwin_rx_tail)
	{
		dwin_rx_buffer[dwin_rx_head] = data;
		dwin_rx_head = next;
	}
}

uint8_t dwin_available(void)
{
	return (uint8_t)((DWIN_RX_BUFFER_SIZE + dwin_rx_head - dwin_rx_tail) % DWIN_RX_BUFFER_SIZE);
}

uint8_t dwin_pull(void)
{
	uint8_t data = dwin_rx_buffer[dwin_rx_tail];
	dwin_rx_tail = (dwin_rx_tail + 1) % DWIN_RX_BUFFER_SIZE;
	return data;
}

/* ===================== PARSER ===================== */

uint8_t dwin_update(void)
{
	static uint8_t state = 0;
	static uint8_t len = 0;
	static uint8_t index = 0;
	static uint8_t tempbuf[40];

	if(dwin_available() == 0) return 0;

	uint8_t data = dwin_pull();

	switch(state)
	{
		case 0: if(data == 0x5A) state = 1; break;
		case 1: if(data == 0xA5) state = 2; else state = 0; break;

		case 2:
			len = data;
			if(len == 0 || len > sizeof(tempbuf)) { state = 0; index = 0; break; }
			index = 0;
			state = 3;
			break;

		case 3:
			tempbuf[index++] = data;

			if(index >= len)
			{
				DWIN.FR_LEN = len;
				DWIN.Command = tempbuf[0];

				if(DWIN.Command != 0x81 && DWIN.Command != 0x83)
				{
					state = 0;
					index = 0;
					return 0;
				}

				DWIN.VP = (len >= 3) ? ((uint16_t)tempbuf[1] << 8) | tempbuf[2] : 0;
				DWIN.VV = (len >= 6) ? ((uint16_t)tempbuf[4] << 8) | tempbuf[5] : 0;

				uint8_t offset = 4;

				if(len > offset)
				{
					DWIN.Number = atol((char*)&tempbuf[offset]);
					strcpy(DWIN.String, (char*)&tempbuf[offset]);
				}

				DWIN.FrameReady = 1;

				state = 0;
				index = 0;
				return 1;
			}
			break;
	}

	return 0;
}

/* ===================== UTIL ===================== */

static inline char hex_digit(uint8_t v)
{
	return (v < 10) ? ('0' + v) : ('A' + (v - 10));
}

void dwin_format_debug(char *buffer, uint8_t max_len)
{
	char num[16];
	uint8_t j = 0, i = 0;

	buffer[j++]='V'; buffer[j++]='P'; buffer[j++]=' '; buffer[j++]='0'; buffer[j++]='x';

	buffer[j++] = hex_digit((DWIN.VP >> 12) & 0x0F);
	buffer[j++] = hex_digit((DWIN.VP >> 8) & 0x0F);
	buffer[j++] = hex_digit((DWIN.VP >> 4) & 0x0F);
	buffer[j++] = hex_digit(DWIN.VP & 0x0F);

	buffer[j++]=' '; buffer[j++]='V'; buffer[j++]='V'; buffer[j++]=' '; buffer[j++]='0'; buffer[j++]='x';

	buffer[j++] = hex_digit((DWIN.VV >> 12) & 0x0F);
	buffer[j++] = hex_digit((DWIN.VV >> 8) & 0x0F);
	buffer[j++] = hex_digit((DWIN.VV >> 4) & 0x0F);
	buffer[j++] = hex_digit(DWIN.VV & 0x0F);

	buffer[j++]=' ';

	ltoa(DWIN.Number, num, 10);

	i = 0;
	while(num[i] && j < max_len-1)
		buffer[j++] = num[i++];

	buffer[j++]=' ';

	i = 0;
	while(DWIN.String[i] && j < max_len-1)
		buffer[j++] = DWIN.String[i++];

	buffer[j] = '\0';
}

/* ===================== HIGH LEVEL FUNCTIONS ===================== */
void DWIN_SET(uint16_t VP, uint16_t VU)//--- Set 16-bit value ---
{
	uint8_t b[8] = {
		0x5A,0xA5,0x05,0x82,
		(uint8_t)(VP>>8),(uint8_t)VP,
		(uint8_t)(VU>>8),(uint8_t)VU
	};
	DWIN_SendBuffer(b,8);
}

void DWIN_SET_HMS(uint16_t VP, uint8_t H, uint8_t M, uint8_t S){
	uint8_t b[12] = {
		0x5A,0xA5,0x09,0x82,
		(uint8_t)(VP>>8),(uint8_t)VP,
		(uint8_t)(H/10),(uint8_t)(H%10),
		(uint8_t)(M/10),(uint8_t)(M%10),
		(uint8_t)(S/10),(uint8_t)(S%10)
	};
	DWIN_SendBuffer(b,12);
}
void DWIN_SET_LONG(uint16_t VP, uint32_t VU)//--- Set 32-bit long value ---
{
	uint8_t *p = (uint8_t*)&VU;
	uint8_t b[10] = {
		0x5A,0xA5,0x07,0x82,
		(uint8_t)(VP>>8),(uint8_t)VP,
		p[3],p[2],p[1],p[0]
	};
	DWIN_SendBuffer(b,10);
}
void DWIN_SendCurret(uint16_t VP, int16_t *currArr){
	uint8_t *p = (uint8_t*)currArr;
	uint8_t b[34] = {
		0x5A,0xA5,0x1F,0x82,
		(uint8_t)(VP>>8),(uint8_t)VP,
		p[1],p[0], p[3],p[2], p[5],p[4],p[7], p[6],p[9], p[8],p[11],p[10],p[13],p[12],
		p[15],p[14], p[17],p[16], p[19],p[18],p[21], p[20],p[23], p[22],p[25],p[24],p[27],p[26]
	};
	DWIN_SendBuffer(b,34);
}
void DWIN_GO_PAGE(uint16_t PG)
{
	if(DWIN.MyType >= 2)//DMG Screen
	{
		uint8_t b[10] = {
			0x5A,0xA5,0x07,0x82,
			0x00,0x84,0x5A,0x01,
			(uint8_t)(PG>>8),(uint8_t)PG
		};
		DWIN_SendBuffer(b,10);
	}
	else//DMT Screen
	{
		uint8_t b[7] = {
			0x5A,0xA5,0x04,0x80,
			0x03,(uint8_t)(PG>>8),(uint8_t)PG
		};
		DWIN_SendBuffer(b,7);
	}
	DWIN.Page = PG; // Update current page
}
void DWIN_Reg(uint8_t Reg, uint16_t PG)//--- Register ---
{
	uint8_t b[7] = {
		0x5A,0xA5,0x04,0x80,
		Reg,(uint8_t)(PG>>8),(uint8_t)PG
	};
	DWIN_SendBuffer(b,7);
}
void DWIN_SET_TEXT(uint16_t VP, const char *VU, uint8_t SIZ)//--- Send text (fixed length) ---
{
	uint8_t len = 3 + SIZ;
	DWIN_Write(0x5A);
	DWIN_Write(0xA5);
	DWIN_Write(len);
	DWIN_Write(0x82);
	DWIN_Write(VP >> 8);
	DWIN_Write(VP & 0xFF);
	for(uint8_t i=0;i<SIZ;i++)
	DWIN_Write(VU[i]);
}
void DWIN_SET_DateTime(uint16_t VP, const DateTime *dt)
{
	char txt[21];
	txt[20]=0;
	DateToString(dt, txt);
	DWIN_SET_TEXT(VP,txt,19);
	//DWIN_SET_TEXT(VP+5,txt+10,10);
	//printLn(txt);
	
}
void DWIN_SET_TEXT_AUTO(uint16_t VP, const char *VU)//--- Send text (auto length) ---
{
	uint8_t SIZ = 0;
	while(VU[SIZ] && SIZ < 50) SIZ++;
	DWIN_SET_TEXT(VP, VU, SIZ);
}
void DWIN_SET_TEXT_FIXED(uint16_t VP, const char *VU, uint8_t MAX_SIZE){
	//--- Send text with fixed width (pad with spaces or truncate) ---
	uint8_t text_len = 0;
	uint8_t i;
	uint8_t final_size;
	uint8_t len;
	
	// Step 1: Calculate actual text length
	while(VU[text_len] && text_len < MAX_SIZE)
	text_len++;
	
	// Step 2: If text is shorter than MAX_SIZE, we need to send spaces
	// If text is longer, we only send MAX_SIZE characters
	
	final_size = MAX_SIZE;  // We will always send MAX_SIZE characters
	
	// Step 3: Prepare and send the packet
	len = 3 + final_size;  // 3 bytes header + data size
	DWIN_Write(0x5A);
	DWIN_Write(0xA5);
	DWIN_Write(len);
	DWIN_Write(0x82);
	DWIN_Write(VP >> 8);
	DWIN_Write(VP & 0xFF);
	
	// Step 4: Send the text (or part of it)
	for(i = 0; i < final_size; i++)
	{
		if(i < text_len)
		DWIN_Write(VU[i]);  // Send actual character
		else
		DWIN_Write(' ');     // Send space (padding)
	}
}
void DWIN_SET_MOBILE_NUMBER(uint16_t VP, long mobile_num){
	char buffer[12]="           ";
	uint8_t i;
	
	// Store as: 10123456789 (without leading zero)
	// Convert to string
	ltoa(mobile_num, buffer, 10);
	
	// Always display 11 digits: '0' + last 10 digits
	// Example: "10123456789" -> "0" + "10123456789" = "010123456789"
	
	uint8_t packet_len = 3 + 11;  // Always 11 digits
	DWIN_Write(0x5A);
	DWIN_Write(0xA5);
	DWIN_Write(packet_len);
	DWIN_Write(0x82);
	DWIN_Write(VP >> 8);
	DWIN_Write(VP & 0xFF);
	
	// Display '0' first
	DWIN_Write('0');
	
	// Then display the stored number (which is 10 or 11 digits)
	// If stored as 10123456789 (11 digits), skip first '1'
	// If stored as 123456789 (9 digits), this won't work properly
	for(i = 0; i < 10; i++)  // Always send 10 digits after the '0'
	{
		if(buffer[i] != '\0')
		DWIN_Write(buffer[i]);
		else
		DWIN_Write(' ');  // Padding if number is shorter
	}
}
void DWIN_CopyPaste(uint16_t VP,uint16_t PicID,uint16_t Xs,uint16_t Ys,uint16_t Xe,uint16_t Ye,uint16_t X, uint16_t Y)
{
	uint8_t b[26] = {
		0x5A,0xA5,0x17,0x82,
		(uint8_t)(VP>>8),(uint8_t)VP,
		0x00,0x06,0x00,0x01,
		(uint8_t)(PicID>>8),(uint8_t)PicID,
		(uint8_t)(Xs>>8),(uint8_t)Xs,
		(uint8_t)(Ys>>8),(uint8_t)Ys,
		(uint8_t)(Xe>>8),(uint8_t)Xe,
		(uint8_t)(Ye>>8),(uint8_t)Ye,
		(uint8_t)(X>>8),(uint8_t)X,
		(uint8_t)(Y>>8),(uint8_t)Y,
		0xFF,0x00
	};
	DWIN_SendBuffer(b,26);
}



