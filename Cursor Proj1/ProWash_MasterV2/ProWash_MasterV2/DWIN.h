/*
PG0 RET:0x10-0x15 , 0x20-0x43,0x50-0x53			|VP:0x200-0x222,0x240-0x24B
PG1	RET:0x60 ,0x61								|
PG2
PG3	RET:0x100-0x11B ,0x120-0x124				|VP:0x224-0x228
PG4
PG5
PG6												|VP:0x250-0x25D , 0x490 � 0x4f0 ,
PG9  RET:0x70-0x90
PG10 RET:0x91-0x96
PG11 RET:0x97-0x98								|VP:0x680-0x6E0
PG12 RET:0x99
PEG13 RET:0x201-0x205,0x220-0x222				|VP:0x300-0x340,0x27
PEG14 RET:0x206-0x20A,0x220-0x222				|VP:0x350-0x390,0x27
PEG15 RET:0x20B-0x20F,0x220-0x222				|VP:0x3A0-0x3E0,0x27
PEG16 RET:0x210-0x214,0x220-0x222				|VP:0x3F0-0x430,0x27
PEG17 RET:0x215-0x219,0x220-0x222				|VP:0x440-0x480,0x27

PEG18 RET:0x9A 									|VP:0x500-0x52F ,0x530-0x55F
PEG19 RET:0x9B , 0x230-0x24F					|VP:0x560-0x561
PEG20 RET:   									|VP:0x570-0x5B0
*/
/*/////// TODO////////

Page 9,send addStock (n=VV-0x70)
<3 for type 1	if(n<max unit in this type )get address = type *16+n
else <9 type 2	if(n-9 <max unit in this type )get address = type *16+n-9 
<21 t3			if(n-21 <max unit in this type )get address = type *16+n-21 
<33  t4			 if(n-33 <max unit in this type )get address = type *16+n-33
Page 19 max unit in this type on page 9
 

*/
#ifndef DWIN_H_
#define DWIN_H_
#include "Config.h"
#define DWIN_RX_BUFFER_SIZE 40
typedef struct {
	uint16_t VP;          // Variable Pointer (Address)
	uint16_t VV;          // Variable Value
	long Number;          // Integer value
	float _float;         // Float value
	char String[30];      // Text buffer
	uint8_t StringLen;    // Text length
	uint8_t FR_LEN;       // Frame length
	uint8_t Command;      // Command byte (0x81 / 0x83 / etc.)
	uint8_t MyType;       // Frame type (defines layout)
	uint8_t FrameReady;   // =1 when full frame parsed
	uint8_t Page;         // Current active page
}DWIN_Frame_t ;
extern DWIN_Frame_t DWIN;

typedef struct {
	uint8_t letter[4];
	uint16_t number;
	uint8_t letterIndex;
	uint8_t numberIndex;
	uint8_t part ;
	char name [25];
	uint32_t mob ;
	
} EditPlate_Ctxt;

extern EditPlate_Ctxt Plate_Ctxt ;
typedef struct {
	char pass [25];	
	char ssid [25];	
} WIFI_SET_T;
extern WIFI_SET_T WIFI_SET ;
typedef struct {	
	uint32_t rfid;	
	char name [25];
	uint8_t ndx ;
	uint8_t pg ;
	
} Edit_USER_Name_T;
extern Edit_USER_Name_T Edit_USER_Name ;

void clearPlate_Ctxt ();
void DWIN_Write(uint8_t data);
void DWIN_SendBuffer(const uint8_t *buf, uint8_t len);
void DWIN_SET(uint16_t VP, uint16_t VU);

void DWIN_SET_HMS(uint16_t VP, uint8_t H, uint8_t M, uint8_t S);
void DWIN_SET_LONG(uint16_t VP, uint32_t VU);
void DWIN_SendCurret(uint16_t VP, int16_t *currArr);
void DWIN_GO_PAGE(uint16_t PG);
void DWIN_Reg(uint8_t Reg, uint16_t PG);
void DWIN_SET_TEXT(uint16_t VP, const char *VU, uint8_t SIZ);
void DWIN_SET_DateTime(uint16_t VP, const DateTime *dt);
void DWIN_SET_TEXT_AUTO(uint16_t VP, const char *VU);
void DWIN_SET_TEXT_FIXED(uint16_t VP, const char *VU, uint8_t MAX_SIZE);
void DWIN_SET_MOBILE_NUMBER(uint16_t VP, long mobile_num);
void DWIN_CopyPaste(uint16_t VP,uint16_t PicID,uint16_t Xs,uint16_t Ys,uint16_t Xe,uint16_t Ye,uint16_t X, uint16_t Y);
void DWIN_Init(uint32_t baud);
ISR(USART3_RX_vect);
uint8_t DWIN_BufferAvailable(void);
uint8_t DWIN_BufferRead(void);
uint8_t DWIN_Read(void);
void DWIN_Debug(void);
void showPlateOld(uint8_t plateIndex);
void showEditPlate(uint8_t n);
void mangArabicKP(uint8_t k);
void DWIN_Task();
void loadPlate(uint8_t plateIndex);
void storePlate(uint8_t plateIndex);



#endif /* DWIN_H_ */