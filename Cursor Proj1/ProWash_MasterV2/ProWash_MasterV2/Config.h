
#ifndef CONFIG_H_
#define CONFIG_H_
#ifndef F_CPU
# define F_CPU 16000000UL
#endif
#include <stdint.h>

#include <avr/io.h>
#include <stdio.h>
#include <avr/eeprom.h>
#include <stdint-gcc.h>
#include <avr/interrupt.h>
#include <util/delay.h>

#include <string.h>
#include <stdlib.h>

#include <stdbool.h>
//#include <D:/AVR_Library/Lib_2006/DWIN_Driver.h >
		
#define RS485_DE_PIN   PG1
#define RS485_DE_PORT  PORTG
#define RS485_DE_DDR   DDRG

#define FRAME_HEADER1 	0x5A
#define FRAME_H1      	0x5A
#define FRAME_HEADER2 	0xA5
#define FRAME_H2      	0xA5
#define FRAME_END     	0xEE


#define INVALID_UNIT		0xFF
#define INVALID_USER		0xFF
#define INVALID_CAR			0xFF
#define INVALID_ADD			0xFF
#define INVALID_			0xFF
#define NOT_FOUND			0xFF
#define MAX_TYPE			12
#define MAX_USER_UNIT		15
#define MAX_ACTIVE_CARS		6
#define NUM_UNITS			30
#define MAX_OPERATORS		10
#define MAX_SHIFT_MGR		4
#define MAX_STOCK_MGR		4

#define PLATE_PLACE_START	0x200
#define UNIT_PLACE_START	0x240
#define myOP operators[opCtx.activeOperator]
	
	
typedef enum {CMD_POLL = 0,	CMD_START,CMD_END,CMD_ERROR} frmType;
typedef enum {ST_IDEAL = 0,ST_RUN,ST_ERR} SlaveST;
enum PinMode_t{	INPUT = 0,	OUTPUT = 1,	INPUT_PULLUP = 2} ;	
typedef struct {
		uint8_t year;  // years since 2025
		uint8_t month;  // 1..12
		uint8_t day;    // 1..31
		uint8_t hour;   // 0..23
		uint8_t min;    // 0..59
		uint8_t sec;    // 0..59
	} DateTime;
	
typedef struct {
		uint16_t header;       // 2 bytes
		uint8_t  length;       // 1 byte
		uint8_t  addr;         // 1 byte
		uint8_t  CMD;          // 1 byte
		uint8_t  req_id;       // 1 byte
		uint8_t  payload[30];  // max 30 bytes
		uint16_t crc16;        // 2 bytes
		uint8_t  end;          // 1 byte
	} Frame_MasterToSlave;
typedef struct __attribute__((packed)) {//from slave 
	uint16_t header;
	uint8_t  addr;
	uint8_t  CMD;
} FrameHeader;

extern uint8_t startFlages[5], endFlages[5];
extern uint8_t unitAdd[40] ;
// Shared frames
extern Frame_MasterToSlave frame;
extern Frame_MasterToSlave rx_frame;

// Shared buffers
extern volatile uint8_t tx_buffer[20];
extern volatile uint8_t rx_buffer[40];
extern volatile uint8_t rx_frameHead;


// Shared state

extern uint8_t length_to_send;
extern uint8_t FRAME_SIZE_MAX;
extern uint8_t slave_addr;
extern uint8_t SendStartSession;
extern uint8_t EditPlate[5];
extern uint8_t ArabicPlates[5][5];
extern uint8_t arabicIndex ,pltIndex;
extern uint8_t dec2bcd(uint8_t v);
extern uint8_t bcd2dec(uint8_t v);
extern uint32_t g_millis;

uint32_t millis(void);
uint32_t DateToSeconds(const DateTime *dt);
DateTime SecondsToDate(uint32_t t);
void DateToString(const DateTime *dt, char *buf);
uint8_t calcCRC();
uint8_t calcCRC_rx();
uint32_t calcDate();
uint8_t getStartFlages(uint8_t flag);
uint8_t getEndFlages(uint8_t flag);
void setStartFlages(uint8_t flag);
void setEndFlages(uint8_t flag);
void clearStartFlages(uint8_t flag);
void clearEndFlages(uint8_t flag);
uint8_t binaryForm( int n);

#endif /* CONFIG_H_ */