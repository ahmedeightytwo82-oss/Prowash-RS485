#ifndef DB_H_
#define DB_H_
//internal EEOROM 
/* 
MAX_ERRORS 21
ERROR_SIZE 5
EEPROM_ERROR_START_ADDR 100 
EEPROM_ERROR_END_ADDR 100 +5*21 -1=204 

MAX_ROWS 12
EEPROM_UNIT_ID_START_ADDR 250
EEPROM_UNIT_ID_SIZE 2   
EEPROM_UNIT_ID_ENDT_ADDR 250 +12*2-1=273 
*/
#define OWNER_NAME_LEN 24   /* owner buffer = OWNER_NAME_LEN + 1 (24 chars + null) */
#define  MAX_ROWS 12

#define EEPROM_UNIT_ID_START_ADDR 250
#include "Config.h"
#include "wiegand.h"
#include "UART.h"
//ESP
#define ESP_FRAME_HEADER_1   0x5A
#define ESP_FRAME_HEADER_2   0xA5
#define ESP_FRAME_END        0xEE  

// EEPROM layout configuration
#define USERS_PER_PAGE    5
#define TOTAL_PAGES       5
#define TOTAL_USERS       25

// Calculate EEPROM addresses
// Each user: 4 bytes (uint32_t) + 25 bytes (char name) = 29 bytes
#define USER_SIZE         (sizeof(uint32_t) + 25)  // 29 bytes
#define PAGE_SIZE         (USERS_PER_PAGE * USER_SIZE)  // 5 * 29 = 145 bytes
#define START_ADDR        300  // Start from beginning of EEPROM

typedef struct{
	uint8_t activeOperator;
	uint8_t selectedSlot;
	uint32_t timer;
} OperatorContext;



// Operator states
typedef enum {
	OP_IDLE = 0,      // No selection
	OP_WAIT_CAR,     // Selecting car/units
	OP_SELECT_UNITS,       // Selection done
	OP_CONFIRM_UNITS
} operatorState;
// Operator events
typedef enum {
	CAR_PRESS = 0,
	UNIT_PRESS,
	ENTER_PRESS,
	EXIT_CAR,
	TIMEOUT
} operatorEvent;
typedef enum {
	OPERATOR_MODE = 0,
	SHIFT_MGR_MODE,
	STOCK_MGR_MODE
} _masterMode;

typedef enum {
	NOT_EXIST=0,
	FREE,
	SELECTED,
}unitState;
typedef enum {
	ESP_FRAME_OPEN_SESSION=0,
	ESP_FRAME_END_SESSION=1,
	ESP_FRAME_CarRecord=2,
	ESP_FRAME_Consumption=3,
	ESP_FRAME_Event=4,
	ESP_FRAME_ACKn,
	ESP_FRAME_ERRO,
	ESP_FRAME_PING
}ESP_FrameTypes;
//_unit
typedef struct __attribute__((packed)) {
	unitState state;
	uint8_t opr;
}_unit ;
//unitType
typedef struct __attribute__((packed)) {
	_unit unit[3];
}unitType ;
//operatorMan
typedef struct __attribute__((packed)) {
	uint8_t state ;
}operatorMan ;
//carPlate
typedef struct __attribute__((packed)) {
	uint8_t letter[4];
	uint16_t number;
	uint8_t state;	//0 NOT_EXIST 1 free  2 selected
} carPlate;
//carId
typedef struct __attribute__((packed)) {
	uint8_t letter[4];
	uint16_t number;
} carId_t;
//CarConsumptionPayload_t
typedef struct __attribute__((packed)) {
	uint32_t dateOffset;        //4B covert to string date epoch "2026-01-01 00:00:00"
	carId_t  carID;				//5B id "ا ب ت 776"
	uint8_t  managerID;         //1B
	uint16_t totalTime;         //2B
	uint16_t waterUsed;         //2B
	uint16_t airUsed;           //2B
	uint16_t electricalUsed;    //2B
	uint16_t chemicalUsed[5];   //10B
	uint16_t polishUsed[4];     //8B 
	uint16_t ppf_body;			//2B
	uint16_t ppf_glass;			//2B all 
} CarConsumptionPayload_t;
extern CarConsumptionPayload_t Consumptions[MAX_ACTIVE_CARS];
//CarSlot
typedef struct __attribute__((packed)) {
	uint8_t ConsAdd;
	uint8_t operatorID;		 
} CarSlot;
//_slotList
typedef struct __attribute__((packed)) {
	CarSlot slots[MAX_ACTIVE_CARS];
	uint8_t noSlots;
} _slotList;
extern _slotList slotList;
extern uint32_t currentEpoch ;
typedef enum{
	SES_IDLE,
	SES_PENDING,
	SES_OPEN_SENT
}sessionState_t;
//UnitOpenSession_t
typedef struct __attribute__((packed)) {
	uint16_t sessionID;
	uint8_t uintID;
	carId_t carID;
	uint8_t operatorID;
	uint32_t startTime;
} UnitOpenSession_t;
//UnitSession
typedef struct __attribute__((packed)) {
	uint16_t sessionID;
    uint8_t uintID;
	carId_t carID;
	uint8_t operatorID;
	uint32_t startTime;
	uint16_t sessionTime;//end Time= startTime+sessionTime to Server
	uint16_t data[8];	

} SessionPayload_t;
typedef struct {
	uint32_t pendingMillis;
	sessionState_t state;
}unitHandling_t;
extern unitHandling_t unitHandling[36];


// Define Car Record structure
typedef struct __attribute__((packed)) {	
	//uint16_t shiftID;       //local link not send to server
	carId_t carID;          //local number
	char ownerName[OWNER_NAME_LEN + 1];  /* 24 chars + null */
	uint32_t mobile;                   /* 4-byte binary; ESP builds JSON with leading '0' */
	
} CarRecord_t;
typedef struct __attribute__((packed)) {
	uint16_t id;
	uint32_t date;     // epoch or offset
	uint32_t time;     // seconds or HHMMSS encoded	
	uint8_t  u_id;
} EventPayload_t;


void handlePendingSessions();
void process_EndSession(uint8_t uID);
uint8_t getUnitId(uint8_t uAdd);

void buildCarRecordFromPlate(CarRecord_t *rec);
void sendCarRecord(CarRecord_t *carRecord);
void clearConsumptions();
void sendTimeStamp(uint8_t) ;
void updateConsumption(SessionPayload_t* ts) ;
int addCarToSlot();
void exitCar(int slotIndex);

void makeOpScrExample();

void addOperatorUnit(uint8_t oprId , uint8_t utIndex);
void removeOperatorUnit(uint8_t utIndex);

void showPlate(int place, carId_t *plate ,uint8_t state);
void clearPlate(int place);
void showType(int typeindex);
void showUnit(int place, unitType *ut);

void updateOpratorScreen();
void cancelOprUints(uint8_t opr);
void cancelOprSelection(uint8_t opr);

void fillOperators();
void fillList();
void fillUnits();
void handelMaster();

/////////////error //////////////
typedef struct {
	uint32_t Date;  // Error timestamp
	uint8_t uID;    // Error ID
} ErrRecorde;
// Circular buffer configuration
#define MAX_ERRORS 21
#define ROW_START_ADD 0x500
#define EEPROM_ERROR_START_ADDR 100  // Starting address in EEPROM
extern uint8_t currentErrPage ;  


extern uint16_t rowTypeUnit[12];
uint8_t getAddress(int unitIndex);
void writeRowTypeUnitToDWIN(void);
void setAddress(int unitIndex, uint8_t address);
void setType(int idx, uint8_t common);
void ShowErrorsPage(uint8_t page);   
void ShowFirstErrPage();
void ShowNextErrPage();
void ShowPrevErrPage();
void EPRM_PutUnitID();
void EPRM_GetUnitID();
void loadRFIDs(void);
void TestSendToESP(void);

   
#endif /* DB_H_ */