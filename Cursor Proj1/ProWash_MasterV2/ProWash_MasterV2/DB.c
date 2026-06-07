#include "DB.h"
#include "DWIN.h"
#include "GPIO.h"
#define ESP_TX_BUFFER_SIZE    128 // Adjust based on your max frame size

volatile uint8_t ESP_TxBuffer[ESP_TX_BUFFER_SIZE   ];
volatile uint8_t ESP_TxLength = 0;
volatile uint8_t ESP_TxIndex = 0; // Tracks the current byte being transmitted
OperatorContext opCtx = {	
	.activeOperator = INVALID_USER,
	.selectedSlot = INVALID_,
	.timer = 0
};

unitHandling_t unitHandling[36];
// Global variables (RAM)
uint8_t ErrorHead = 0;      // Current write position (0-20)
uint8_t ErrorCount = 0;     // Total stored errors (0-21)
uint8_t currentErrPage = 0;     // (0-2)

uint8_t shiftCars =0;

uint32_t shift_millis=0;
CarConsumptionPayload_t Consumptions[MAX_ACTIVE_CARS];
_slotList slotList;
SessionPayload_t unitSessions[NUM_UNITS];
unitType unitTypes[MAX_TYPE] ;
operatorMan operators[MAX_OPERATORS];

uint32_t currentEpoch ;

uint32_t r_RFID ;
uint32_t userRFIDs[25];
uint32_t *operatorCards= &userRFIDs[10];
uint32_t *shiftManagerCards= &userRFIDs[0];
uint32_t *stockManagerCards= &userRFIDs[5];

_masterMode masterMode =OPERATOR_MODE ;



uint16_t rowTypeUnit[12] = {
	0xA231,  // com=0xA, u0=0x2, u1=0x3, u2=0x1  ? Address: 0xA2, 0xA3, 0xA1
	0x1A11,  // com=0x1, u0=0xA, u1=0x1, u2=0x1  ? Address: 0x1A, 0x11, 0x11
	0x2031,  // com=0x2, u0=0x0, u1=0x3, u2=0x1  ? Address: 0x20, 0x23, 0x21
	0xB456,  // com=0xB, u0=0x4, u1=0x5, u2=0x6  ? Address: 0xB4, 0xB5, 0xB6
	0xC789,  // com=0xC, u0=0x7, u1=0x8, u2=0x9  ? Address: 0xC7, 0xC8, 0xC9
	0xD0EF,  // com=0xD, u0=0x0, u1=0xE, u2=0xF  ? Address: 0xD0, 0xDE, 0xDF
	0xE123,  // com=0xE, u0=0x1, u1=0x2, u2=0x3  ? Address: 0xE1, 0xE2, 0xE3
	0xF456,  // com=0xF, u0=0x4, u1=0x5, u2=0x6  ? Address: 0xF4, 0xF5, 0xF6
	0x1122,  // com=0x1, u0=0x1, u1=0x2, u2=0x2  ? Address: 0x11, 0x12, 0x12
	0x3344,  // com=0x3, u0=0x3, u1=0x4, u2=0x4  ? Address: 0x33, 0x34, 0x34
	0x5566,  // com=0x5, u0=0x5, u1=0x6, u2=0x6  ? Address: 0x55, 0x56, 0x56
	0x7788   // com=0x7, u0=0x7, u1=0x8, u2=0x8  ? Address: 0x77, 0x78, 0x78
};
uint8_t getAddress(int unitIndex) {
	int arrayIndex = unitIndex / 3;  
	int unitPos = unitIndex % 3;    
	
	uint16_t entry = rowTypeUnit[arrayIndex];
	uint8_t common = (entry >> 12) & 0x0F;
	uint8_t low = 0;
	
	switch(unitPos) {
		case 0: low = (entry >> 8) & 0x0F; break;
		case 1: low = (entry >> 4) & 0x0F; break;
		case 2: low = entry & 0x0F; break;
	}
	
	return (common << 4) | low;
}
uint8_t getUnitVal(int unitIndex) {
	int arrayIndex = unitIndex / 3;
	int unitPos = unitIndex % 3;
	
	uint16_t entry = rowTypeUnit[arrayIndex];	
	printSI_Ln("entry ",entry);
	uint8_t low = 0;
	
	switch(unitPos) {
		case 0: low = (entry >> 8) & 0x0F; break;
		case 1: low = (entry >> 4) & 0x0F; break;
		case 2: low = entry & 0x0F; break;
	}
	
	return  low;
}
void setAddress(int unitIndex, uint8_t address) {
	printIntLn(unitIndex);
	printIntLn(address);
	int idx = unitIndex / 3;
	int pos  = unitIndex % 3;
	
	uint16_t entry = rowTypeUnit[idx];
	uint8_t common = (address >> 4) & 0x0F;
	uint8_t low = address & 0x0F;
	
	//change common
	entry = (entry & 0x0FFF) | (common << 12);
	//change low
	switch(pos ) {
		case 0: 
			entry = (entry & 0xF0FF) | (low << 8);
			DWIN_SET(ROW_START_ADD+1 + (idx*4), low);
			break;
		case 1: 
			entry = (entry & 0xFF0F) | (low << 4);
			DWIN_SET(ROW_START_ADD+2 + (idx*4), low);
			break;
		case 2: 
			entry = (entry & 0xFFF0) | low; 
			DWIN_SET(ROW_START_ADD+3 + (idx*4), low);
			break;
	}
	
	rowTypeUnit[idx] = entry;
	
}
void setType(int idx, uint8_t common) {
	if(idx<0||idx>12) return ;
	printIntLn(common);
	common &= 0x0F;	
	uint16_t entry = rowTypeUnit[idx];	
	entry = (entry & 0x0FFF) | (common << 12);//change common
	DWIN_SET(ROW_START_ADD + (idx*4), common);
	rowTypeUnit[idx] = entry;
}

void writeRowTypeUnitToDWIN(void) {
	for(int i = 0; i < 12; i++) {
		uint16_t entry = rowTypeUnit[i];
		
		// Common (4 bits) -> 0x1F0 + (i*4)
		uint8_t common = (entry >> 12) & 0x0F;
		DWIN_SET(ROW_START_ADD + (i*4), common);
		
		// Unit0 low 4 bits
		uint8_t u0 = (entry >> 8) & 0x0F;
		DWIN_SET(ROW_START_ADD+1 + (i*4), u0);
		
		// Unit1 low 4 bits
		uint8_t u1 = (entry >> 4) & 0x0F;
		DWIN_SET(ROW_START_ADD+2 + (i*4), u1);
		
		// Unit2 low 4 bits
		uint8_t u2 = entry & 0x0F;
		DWIN_SET(ROW_START_ADD+3 + (i*4), u2);
	}
}

void process_EndSession(uint8_t uID){
	removeOperatorUnit(uID);
}
uint8_t getUnitId(uint8_t uAdd){
	for(uint8_t u=0;u<40;u++) if(uAdd==unitAdd[u]) return u ;
	return INVALID_UNIT ;
}
void Process_Rx_Frame(uint8_t *buf, uint8_t len){
	// Minimum frame length: HEADER(2) +len+ ADDR + CMD + CRC(2) + END = 8
	if(len < 8) return;
	// Cast header
	FrameHeader *hdr = (FrameHeader *)buf;

	// Check header
	if(hdr->header != 0xA55A) return;

	uint8_t addr = hdr->addr;
	uint8_t cmd  = hdr->CMD;
   //if(addr=33)printLn("sens");
	// Payload starts after header
	int16_t *payload =(int16_t*) (buf + sizeof(FrameHeader));

	// CRC and END positions depend on total length
	//uint16_t crc_rx = ((uint16_t)buf[len-3] << 8) | buf[len-2];
	uint8_t  end    = buf[len-1];

	// Check end byte
	if(end != FRAME_END) return;

	// Calculate CRC on all bytes before CRC
	//uint16_t crc_calc = 0;//calc_crc16(buf, len-3);
	//if(crc_calc != crc_rx) return;

	// ---- Frame is valid here ----

	switch(cmd){
		case CMD_POLL:		
		 //printLn("CMD_POLL");
		break;

		case CMD_ERROR:
		break;

		case CMD_END:
		 printLn("CMD_END<<<<<<<<<");
		 printIntLn(payload[0]);
		 printIntLn(payload[1]);
		 uint8_t uID=getUnitId(addr);
		 if(uID!=INVALID_UNIT){
			 process_EndSession(uID);
		 }
		break;

		default:
		printLn("Unknown");
		// Unknown command
		break;
	}
}

uint16_t spentSec(){
	return((g_millis-shift_millis)/1000);
}
void fillOperators(){
	for (uint8_t i = 0; i < 10; i++) {		
		operators[i].state=OP_IDLE;		
	}
}
void fillUnits(){
	for(uint8_t i = 0; i < MAX_TYPE; i++){
		uint8_t end = 0;

		for(uint8_t j = 0; j < 3; j++){

			uint8_t val = getUnitVal(i * 3 + j);
			printIntLn(val);
			if(end || val == 0){
				end = 1;
				unitTypes[i].unit[j].state = NOT_EXIST;
			}
			else{
				unitTypes[i].unit[j].state = FREE;
			}

			unitTypes[i].unit[j].opr = INVALID_USER;
		}
	}
}
void makeOpScrExample(){

	Consumptions[0].carID.letter[0]=3;
	Consumptions[0].carID.letter[1]=6;
	Consumptions[0].carID.number=98;
	

	Consumptions[1].carID.letter[0]=20;
	Consumptions[1].carID.letter[1]=15;
	Consumptions[1].carID.number=105;
	

	Consumptions[2].carID.letter[0]=5;
	Consumptions[2].carID.letter[1]=17;
	Consumptions[2].carID.number=75;
	

	Consumptions[3].carID.letter[0]=13;
	Consumptions[3].carID.letter[1]=16;
	Consumptions[3].carID.number=54;
	

	Consumptions[4].carID.letter[0]=23;
	Consumptions[4].carID.letter[1]=13;
	Consumptions[4].carID.number=245;
	

	Consumptions[5].carID.letter[0]=7;
	Consumptions[5].carID.letter[1]=9;
	Consumptions[5].carID.number=63;
	
	slotList.slots[0].ConsAdd=0;
	slotList.slots[0].operatorID=0;
	
	slotList.slots[1].ConsAdd=1;
	slotList.slots[1].operatorID=1;
	
	slotList.slots[2].ConsAdd=2;
	slotList.slots[2].operatorID=2;
	
	slotList.slots[3].ConsAdd=3;
	slotList.slots[3].operatorID=INVALID_USER;
	
	slotList.slots[4].ConsAdd=INVALID_ADD;
	slotList.slots[4].operatorID=INVALID_USER;
	
	slotList.slots[5].ConsAdd=INVALID_ADD;
	slotList.slots[5].operatorID=INVALID_USER;
	slotList.noSlots=4;
}
void updateSlot(uint8_t i){
	carId_t *c = &Consumptions[slotList.slots[i].ConsAdd].carID ;
	uint8_t state=FREE;
	if(slotList.slots[i].operatorID!=INVALID_USER)state=SELECTED;
	showPlate(PLATE_PLACE_START + i * 6, c,state);
}
void updateOpratorScreen(){
	for (uint8_t i = 0; i < 6; i++) {
		if(i<slotList.noSlots&&slotList.slots[i].ConsAdd<MAX_ACTIVE_CARS){
			 updateSlot(i);
		}
		else clearPlate(i);
	}
	// Display all unit types (shared for all cars)
	for (uint8_t t = 0; t < MAX_TYPE; t++) {
		showType(t);
	}
}
void cancelOprUints(uint8_t opr){
	if(opr>=MAX_OPERATORS) return;
	for(uint8_t i = 0; i < MAX_TYPE; i++){
		for(uint8_t j = 0; j < 3; j++){
			if(unitTypes[i].unit[j].opr==opr){
				unitTypes[i].unit[j].opr=INVALID_USER;
				if(unitTypes[i].unit[j].state>FREE){
					unitTypes[i].unit[j].state=FREE;
					setEndFlages(i*3+j);
					sendTimeStamp(i*3+j);
				}
				 
			}
		}
	}
}
void cancelOprSelection(uint8_t opr){
	if(opr>=MAX_OPERATORS)return ;
	 printLn("cancelOprSelection");
	cancelOprUints(opr);	
	for(uint8_t slt=0;slt<slotList.noSlots;slt++){
		if(slotList.slots[slt].operatorID==opr) {			
			 slotList.slots[slt].operatorID=INVALID_USER;			 
			 break;
		}
	}
	updateOpratorScreen();
}
/////////////ESP Sending Functions 
uint16_t ESP_CRC16(const uint8_t* data, uint16_t len){
	uint16_t crc = 0xFFFF;

	for(uint16_t i = 0; i < len; i++) {

		crc ^= data[i];

		for(uint8_t j = 0; j < 8; j++) {

			if(crc & 1)
			crc = (crc >> 1) ^ 0xA001;
			else
			crc >>= 1;
		}
	}

	return crc;
}
void EnableSendToESP(uint8_t i){
	// 3. Trigger Interrupt Transmission Safely
	// Disable interrupts briefly to prevent race conditions during state reset
	uint8_t sreg = SREG;
	cli();
	
	ESP_TxLength = i;
	ESP_TxIndex = 0; // Reset transmit index to the beginning
	
	// Enable global interrupts and the USART2 Data Register Empty Interrupt
	SREG = sreg;
	UCSR2B |= (1 << UDRIE2);
}
bool ESP_SendFrame(uint8_t type, const void* payload, uint8_t payloadLen){
	uint8_t i = 0;
	uint8_t frameBuf[ESP_TX_BUFFER_SIZE];
	uint8_t frameLen = payloadLen + 3;// payload + CRC(2) + END(1)
	if ((payloadLen + 7) > ESP_TX_BUFFER_SIZE)//  header(2) + type(1) + len(1) + CRC(2) + END(1)
	return false;

	// Header
	frameBuf[i++] = ESP_FRAME_HEADER_1;
	frameBuf[i++] = ESP_FRAME_HEADER_2;

	// Type + Length
	frameBuf[i++] = type;
	frameBuf[i++] = frameLen;

	// Payload
	memcpy(&frameBuf[i], payload, payloadLen);
	i += payloadLen;

	// CRC over: TYPE + LEN + PAYLOAD
	uint16_t crc = ESP_CRC16(&frameBuf[2], payloadLen + 2);

	frameBuf[i++] = (uint8_t)(crc & 0xFF);
	frameBuf[i++] = (uint8_t)(crc >> 8);

	// END
	frameBuf[i++] = ESP_FRAME_END;

	for (uint8_t n = 0; n < i; n++) {
		ESP_TxBuffer[n] = frameBuf[n];
	}
	EnableSendToESP(i);

	return true;
}


void sendTimeStamp(uint8_t unitID){
 ESP_SendFrame(ESP_FRAME_END_SESSION,&unitSessions[unitID],sizeof(SessionPayload_t));
}
void sendConsumption(CarConsumptionPayload_t *carCons){
	ESP_SendFrame(ESP_FRAME_Consumption,carCons,sizeof(CarConsumptionPayload_t)	);
}
void sendEvent(EventPayload_t *evt){
	ESP_SendFrame(ESP_FRAME_Event, evt, sizeof(EventPayload_t));
}
void buildCarRecordFromPlate(CarRecord_t *rec){
	memset(rec, 0, sizeof(CarRecord_t));
	rec->carID.letter[0] = Plate_Ctxt.letter[0];
	rec->carID.letter[1] = Plate_Ctxt.letter[1];
	rec->carID.letter[2] = Plate_Ctxt.letter[2];
	rec->carID.letter[3] = Plate_Ctxt.letter[3];
	rec->carID.number = Plate_Ctxt.number;
	strncpy(rec->ownerName, Plate_Ctxt.name, OWNER_NAME_LEN);
	rec->ownerName[OWNER_NAME_LEN] = '\0';
	rec->mobile = Plate_Ctxt.mob;
}

void sendCarRecord(CarRecord_t *carRecord){
	ESP_SendFrame(ESP_FRAME_CarRecord,carRecord,sizeof(CarRecord_t));
}
void TestSendToESP(){
	static CarRecord_t testCar;
	char ownerBuf[8];

	unitSessions[0].sessionID=103;
	unitSessions[0].uintID=1;	
	unitSessions[0].carID.letter[0]=1;
	unitSessions[0].carID.letter[1]=2;
	unitSessions[0].carID.letter[2]=3;
	unitSessions[0].carID.letter[3]=0;
	
	unitSessions[0].carID.number=111;
	
	unitSessions[0].operatorID=1;
	
	unitSessions[0].startTime =49987766;
		
	unitSessions[0].sessionTime=37787 ;	
	
	unitSessions[0].data[0]=4;
	unitSessions[0].data[1]=5;

	testCar.carID.letter[0] = 1;
	testCar.carID.letter[1] = 2;
	testCar.carID.letter[2] = 3;
	testCar.carID.letter[3] = 0;
	testCar.carID.number = 111;
	strcpy(testCar.ownerName, "Ahmed Test");
	testCar.mobile = 1015614049UL;

	Consumptions[0].carID.letter[0] = testCar.carID.letter[0];
	Consumptions[0].carID.letter[1] = testCar.carID.letter[1];
	Consumptions[0].carID.letter[2] = testCar.carID.letter[2];
	Consumptions[0].carID.letter[3] = testCar.carID.letter[3];
	Consumptions[0].carID.number = testCar.carID.number;

	Consumptions[0].managerID = 1;
	while(1){
		unitSessions[0].sessionID++;
		unitSessions[0].carID.letter[0]++;
		unitSessions[0].sessionTime+=2399;
		unitSessions[0].carID.number++;
		unitSessions[0].uintID++;
		sendTimeStamp(0);
		_delay_ms(3000);
		
		Consumptions[0].totalTime+=39990;
		Consumptions[0].waterUsed=200;
		Consumptions[0].airUsed=250;
		Consumptions[0].electricalUsed=150;
		Consumptions[0].carID.letter[0] = unitSessions[0].carID.letter[0];
		Consumptions[0].carID.letter[1] = unitSessions[0].carID.letter[1];
		Consumptions[0].carID.letter[2] = unitSessions[0].carID.letter[2];
		Consumptions[0].carID.letter[3] = unitSessions[0].carID.letter[3];
		Consumptions[0].carID.number = unitSessions[0].carID.number;
		sendConsumption(&Consumptions[0]);
		_delay_ms(3000);
		
		
		testCar.carID.letter[0] = unitSessions[0].carID.letter[0];
		testCar.carID.letter[1] = unitSessions[0].carID.letter[1];
		testCar.carID.letter[2] = unitSessions[0].carID.letter[2];
		testCar.carID.letter[3] = unitSessions[0].carID.letter[3];
		testCar.carID.number = unitSessions[0].carID.number;
		testCar.mobile++;
		sprintf(ownerBuf, "Tst %u", (unsigned)1);
		strncpy(testCar.ownerName, ownerBuf, OWNER_NAME_LEN);
		testCar.ownerName[OWNER_NAME_LEN] = '\0';
		sendCarRecord(&testCar);
		_delay_ms(3000);
	}
	
}
//////////////////////////////////////////
void updateConsumption(SessionPayload_t* ts) {
	
}
void clearConsumptions(){
	for(uint8_t i = 0; i < MAX_ACTIVE_CARS; i++) Consumptions[i].carID.number=0;
}
int addCarToSlot(){
	if(slotList.noSlots>=MAX_ACTIVE_CARS) return 0;
	//search for first empty cons. and link it  this car and this slot 
	for(uint8_t i = 0; i < MAX_ACTIVE_CARS; i++){
		if(Consumptions[i].carID.number==0){	
			printSI_Ln("Linked to Cons Index: ", i);	
			Consumptions[i].carID.letter[0]=Plate_Ctxt.letter[0];
			Consumptions[i].carID.letter[1]=Plate_Ctxt.letter[1];
			Consumptions[i].carID.letter[2]=Plate_Ctxt.letter[2];
			Consumptions[i].carID.letter[3]=Plate_Ctxt.letter[3];
			Consumptions[i].carID.number=Plate_Ctxt.number;
			slotList.slots[slotList.noSlots].ConsAdd=i;
			slotList.slots[slotList.noSlots].operatorID=INVALID_USER;
			slotList.noSlots++;
			updateSlot(slotList.noSlots);
			//send feedBack Frame to ESP32 
			return 1;
		}
	}
	return 0;
}
void exitCar(int slotIndex)
{
	printLn("exitCar");

	if(slotIndex >= slotList.noSlots) return;

	uint8_t consAdd = slotList.slots[slotIndex].ConsAdd;
	uint8_t operatorID = slotList.slots[slotIndex].operatorID;

	if(operatorID!=INVALID_USER)cancelOprSelection(operatorID);

	for(uint8_t i = slotIndex; i < slotList.noSlots - 1; i++){
		slotList.slots[i] = slotList.slots[i + 1];
	}

	slotList.noSlots--;

	slotList.slots[slotList.noSlots].ConsAdd = INVALID_ADD;
	slotList.slots[slotList.noSlots].operatorID = INVALID_USER;

	if(consAdd < MAX_ACTIVE_CARS){
		Consumptions[consAdd].carID.number = 0;
	}

	updateOpratorScreen();
}
void showPlate(int place, carId_t *plate,uint8_t state){
	for (uint8_t i = 0; i < 4; i++) {
		DWIN_SET(place + i, plate->letter[i]);
	}
	
	DWIN_SET(place+4 , plate->number);
	DWIN_SET(place+5 , state==SELECTED);
}
void clearPlate(int place){
	place=PLATE_PLACE_START+6*place;
	for (uint8_t i = 0; i < 4; i++) {
		DWIN_SET(place + i, 0);
	}
	
	DWIN_SET(place+4 , 0);
	DWIN_SET(place+5 , 0);
}
void showType(int typeindex){
	unitType *ut=&unitTypes[typeindex];
	int v=ut->unit[0].state+3*ut->unit[1].state+9*ut->unit[2].state;
	DWIN_SET(UNIT_PLACE_START + typeindex, v);
}


uint8_t isOperatorCard(uint32_t cardID)
{
	for (uint8_t i = 0; i < 15; i++){
		if (operatorCards[i] == cardID)
		return i+10;
	}
	return NOT_FOUND;
}
uint8_t isShiftManagerCard(uint32_t cardID)
{
	for (uint8_t i = 0; i < 5; i++)
	{
		if (shiftManagerCards[i] == cardID)
		return i;
	}
	return NOT_FOUND;
}
uint8_t isStockManagerCard(uint32_t cardID)
{
	for (uint8_t i = 0; i < 5; i++)
	{
		if (stockManagerCards[i] == cardID)
		return i+5;
	}
	return NOT_FOUND;
}
uint8_t readRFID(uint32_t *cardID){
	//if success  *cardID = vale return 1
	if (WIEGAND_Available()) {
		*cardID = WIEGAND_GetCode();
		//uint8_t  type = WIEGAND_GetType();
		// process card
		printLongLn(*cardID);
		Edit_USER_Name.rfid=*cardID;
		DWIN_SET_LONG(0x5B0,Edit_USER_Name.rfid);
		
		return 1;
	}
	return 0;
}
void endSelect(){	
	printLn("endSelect");
	opCtx.activeOperator = INVALID_USER;
	opCtx.selectedSlot = INVALID_;

	myOP.state = OP_IDLE;
}
void handleOperatorMode(){
	// Only process operations if an operator is actively logged in
	if(opCtx.activeOperator != INVALID_USER){
		switch(myOP.state){
			case OP_WAIT_CAR:
			if(DWIN.VP == 0x1){
				// User selected a car slot (0x10 to 0x15 -> Slot 0 to 5)
				if(DWIN.VV >= 0x10 && DWIN.VV <= 0x15){
					opCtx.selectedSlot = DWIN.VV - 0x10;
					if(opCtx.selectedSlot < slotList.noSlots){
						// Check if the car slot is unassigned
						if(slotList.slots[opCtx.selectedSlot].operatorID == INVALID_USER){
							slotList.slots[opCtx.selectedSlot].operatorID = opCtx.activeOperator;
							myOP.state = OP_SELECT_UNITS;
							updateOpratorScreen();
							printLn("OP_SELECT_UNITS");
							opCtx.timer = g_millis; // Reset timer for Unit selection stage
						}
					}
				}
				// User pressed unit, enter, or exit car BEFORE selecting a car
				else if((DWIN.VV >= 0x20 && DWIN.VV <= 0x4B) || DWIN.VV == 0x50 || DWIN.VV == 0x51){
					DWIN_SET(0x46, 1); // Display "Select Car First" message
					// Note: To eliminate _delay_ms entirely, consider using an asynchronous timer flag.
					_delay_ms(200);
					DWIN_SET(0x46, 0); // FIX: Send 0 to clear the warning message on DWIN
					printLn("Select Car First");
				}
			}
			
			// 10-second timeout check for Car selection
			if(g_millis - opCtx.timer > 10000){
				printLn("Timeout: Exiting Wait Car");
				cancelOprSelection(opCtx.activeOperator);
				endSelect();
			}
			break;

			case OP_SELECT_UNITS:
			if(DWIN.VP == 0x1){
				// Selecting unit profiles (0x20 to 0x43)
				if(DWIN.VV >= 0x20 && DWIN.VV <= 0x43){
					uint8_t uIndex = DWIN.VV - 0x20;
					addOperatorUnit(opCtx.activeOperator, uIndex);
					opCtx.timer = g_millis; // Refresh timer on every interaction
				}
				// ENTER pressed (Confirming selections)
				else if(DWIN.VV == 0x50){
					endSelect();
					opCtx.activeOperator = INVALID_USER; // Log out operator after completing transaction
					myOP.state = OP_IDLE;
				}
				// EXIT CAR pressed
				else if(DWIN.VV == 0x51){
					exitCar(opCtx.selectedSlot);
					endSelect();
				}
			}
			
			// FIX: Added timeout resolution and state reset for unit selection stage
			if(g_millis - opCtx.timer > 10000){
				printLn("Timeout: Exiting Select Units");
				cancelOprSelection(opCtx.activeOperator);
				endSelect();
			}
			break;
			
			default:
			break;
		}
	}

	// --- RFID Card Scanning Layer ---
	r_RFID = 0;
	uint8_t cardIndex = NOT_FOUND;
	
	if (readRFID(&r_RFID)){
		// 1. Check Operator Cards
		cardIndex = isOperatorCard(r_RFID);
		if (cardIndex != NOT_FOUND){
			printIntLn(cardIndex);
			
			// FIX: Only cancel the previous active operator's selections if they are logging out
			if(opCtx.activeOperator != INVALID_USER ) {
				cancelOprSelection(opCtx.activeOperator);
			}
			
			opCtx.activeOperator = cardIndex-10;
			cancelOprSelection(opCtx.activeOperator);//init new user by drop all past selection
			printLn("Enter WAIT CAR");
			updateOpratorScreen();
			myOP.state = OP_WAIT_CAR;
			opCtx.timer = g_millis; // Initialize state timer
			return;
		}
		
		// 2. Check Shift Manager Cards
		cardIndex = isShiftManagerCard(r_RFID);
		if (cardIndex != NOT_FOUND){
			DWIN_GO_PAGE(2);
			return;
		}
		
		// 3. Check Stock Manager Cards
		cardIndex = isStockManagerCard(r_RFID);
		if (cardIndex != NOT_FOUND){
			DWIN_GO_PAGE(7);
			return;
		}
	}
}

void handleShiftManagerMode(){
	
}
void handleStockManagerMode(){
	
}
void handelMaster(){
	if (!(PINF & (1 << PF1))) {
		DWIN_GO_PAGE(10);
		_delay_ms(500);
	}
	handleOperatorMode();	
}

void addOperatorUnit(uint8_t oprId , uint8_t utIndex){
	printLn("addOperatorUnit"); 
	if(utIndex>=MAX_TYPE*3) return;
	if(unitTypes[utIndex/3].unit[utIndex%3].state == NOT_EXIST) return;
	printLn("addOperatorUnit");
	if(unitTypes[utIndex/3].unit[utIndex%3].state == FREE){
		unitTypes[utIndex/3].unit[utIndex%3].state=SELECTED;
		unitTypes[utIndex/3].unit[utIndex%3].opr=oprId;
		showType(utIndex/3);
		setStartFlages(utIndex);
		unitSessions[utIndex].uintID = utIndex;
		unitSessions[utIndex].startTime = spentSec();
		unitHandling[utIndex].pendingMillis = g_millis;
		unitHandling[utIndex].state = SES_PENDING;
		
		 return;
	}
// 	if(unitTypes[utIndex/3].unit[utIndex%3].opr==oprId){
// 		unitTypes[utIndex/3].unit[utIndex%3].opr=INVALID_USER;
// 		unitTypes[utIndex/3].unit[utIndex%3].state=FREE;
// 		showType(utIndex/3);
// 	}
	
}
void removeOperatorUnit(uint8_t utIndex){
	if(utIndex>MAX_TYPE*3) return;
	if(unitTypes[utIndex/3].unit[utIndex%3].state == NOT_EXIST) return;
	printLn("removeOperatorUnit");
	if(unitTypes[utIndex/3].unit[utIndex%3].state == SELECTED){
		unitTypes[utIndex/3].unit[utIndex%3].state=FREE;
		unitTypes[utIndex/3].unit[utIndex%3].opr=INVALID_USER;
		showType(utIndex/3);
		return;
	}
	
	
}
void EpochToString(uint32_t epoch, char *buffer){
	// Convert epoch seconds to date/time string format (DD-MM-YYYY HH:MM:SS)
	// Epoch start: 1-1-2026 00:00:00
	uint32_t remaining = epoch;
	uint8_t daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
	
	uint16_t year = 2026;
	uint8_t month = 1;
	uint8_t day = 1;
	uint8_t hour = 0;
	uint8_t minute = 0;
	uint8_t second = 0;
	
	// Extract time (86400 seconds per day)
	uint32_t days = remaining / 86400;
	remaining = remaining % 86400;
	
	hour = remaining / 3600;
	remaining = remaining % 3600;
	minute = remaining / 60;
	second = remaining % 60;
	
	// Extract date
	while(days > 0)
	{
		uint8_t daysInCurrentMonth = daysInMonth[month - 1];
		
		// Check for leap year
		if(month == 2 && (year % 4 == 0))
		{
			daysInCurrentMonth = 29;
		}
		
		if(days >= daysInCurrentMonth)
		{
			days -= daysInCurrentMonth;
			month++;
			if(month > 12)
			{
				month = 1;
				year++;
			}
		}
		else
		{
			day += days;
			days = 0;
		}
	}
	
	// Format string: "DD-MM-YYYY HH:MM:SS"
	sprintf(buffer, "%02d-%02d-%04d %02d:%02d:%02d", day, month, year, hour, minute, second);
}
////////////Error/////////////
void PushError(uint32_t date, uint8_t uID){
	uint16_t addr;	
	// Calculate EEPROM address for current head position
	// Each record = 4 bytes (Date) + 1 byte (uID) = 5 bytes
	addr = EEPROM_ERROR_START_ADDR + (ErrorHead * 5);
	
	// Write Date (uint32_t) to EEPROM (4 bytes)
	eeprom_write_byte((uint8_t*)addr, (date >> 24) & 0xFF);
	eeprom_write_byte((uint8_t*)(addr + 1), (date >> 16) & 0xFF);
	eeprom_write_byte((uint8_t*)(addr + 2), (date >> 8) & 0xFF);
	eeprom_write_byte((uint8_t*)(addr + 3), date & 0xFF);
	
	// Write uID (uint8_t) to EEPROM
	eeprom_write_byte((uint8_t*)(addr + 4), uID);
	
	// Move head forward (circular)
	ErrorHead = (ErrorHead + 1) % MAX_ERRORS;
	
	// Increment count until reaching maximum
	if(ErrorCount < MAX_ERRORS)
	ErrorCount++;
	
	// Save head and count to EEPROM (at reserved addresses)
	eeprom_write_byte((uint8_t*)(EEPROM_ERROR_START_ADDR + 105), ErrorHead);
	eeprom_write_byte((uint8_t*)(EEPROM_ERROR_START_ADDR + 106), ErrorCount);
}
void InitErrorBuffer(void)
{
	// Restore head and count from EEPROM
	ErrorHead = eeprom_read_byte((uint8_t*)(EEPROM_ERROR_START_ADDR + 105));
	ErrorCount = eeprom_read_byte((uint8_t*)(EEPROM_ERROR_START_ADDR + 106));
	
	// Validate values (prevent corruption)
	if(ErrorHead >= MAX_ERRORS)
	ErrorHead = 0;
	if(ErrorCount > MAX_ERRORS)
	ErrorCount = 0;
}
uint8_t GetError(uint8_t index, ErrRecorde *err){
	// Get error by index (0 = newest, ErrorCount-1 = oldest)
	// Returns 1 if successful, 0 if index is invalid
	err->Date=31547344;
	err->uID=3;
	return 1;
	uint16_t addr;
	int8_t pos;
	
	// Check if index is valid
	if(index >= ErrorCount)
	return 0;
	
	// Calculate actual position in circular buffer
	// Newest error is at (ErrorHead - 1), oldest at (ErrorHead - ErrorCount)
	pos = ErrorHead - 1 - index;
	if(pos < 0)
	pos += MAX_ERRORS;
	
	// Calculate EEPROM address (5 bytes per record)
	addr = EEPROM_ERROR_START_ADDR + (pos * 5);
	
	// Read Date (uint32_t) from EEPROM (4 bytes)
	err->Date = ((uint32_t)eeprom_read_byte((uint8_t*)addr) << 24) |
	((uint32_t)eeprom_read_byte((uint8_t*)(addr + 1)) << 16) |
	((uint32_t)eeprom_read_byte((uint8_t*)(addr + 2)) << 8) |
	eeprom_read_byte((uint8_t*)(addr + 3));
	
	// Read uID (uint8_t) from EEPROM
	err->uID = eeprom_read_byte((uint8_t*)(addr + 4));
	
	return 1;
}
void ShowErrorsPage(uint8_t page){
	// Display errors on current page (0, 1, or 2)
	// Each page shows 7 records with:
	// - Record number: VP 0x250, 0x251, 0x252, ... 0x256
	// - Date (text):   VP 0x490, 0x4A0, 0x4B0, ... 0x4F0
	// - Time (text):   VP 0x498, 0x4A8, 0x4B8, ... 0x4F8
	ErrorCount=16;
	uint8_t startIndex;
	uint8_t endIndex;
	uint8_t recordCount;
	ErrRecorde err;
	char dateTimeStr[25];
	
	// Calculate which errors to show (7 per page)
	startIndex = page * 7;
	endIndex = startIndex + 7;
	
	if(endIndex > ErrorCount)
	endIndex = ErrorCount;
	
	recordCount = endIndex - startIndex;
	

	
	// Display actual errors
	for(uint8_t i = 0; i < recordCount; i++)
	{
		// Get error from EEPROM (index = startIndex + i)
		if(GetError(startIndex + i, &err)){
			DWIN_SET(0x250 + i, startIndex + i + 1);
			DWIN_SET(0x257 + i, err.uID);
			EpochToString(err.Date, dateTimeStr);  // Format: "DD-MM-YYYY HH:MM:SS"
			DWIN_SET_TEXT_FIXED(0x490 + (i * 0x10), dateTimeStr, 10);//DD-MM-YYYY
			DWIN_SET_TEXT_FIXED(0x498 + (i * 0x10), dateTimeStr + 11, 8);//HH:MM:SS			
		}
	}
	for(uint8_t i = recordCount; i < 7; i++){		
		DWIN_SET(0x250 + i, 0);// Clear record number
		DWIN_SET(0x257 + i, 0);
		DWIN_SET_TEXT_FIXED(0x490 + (i * 0x10), "----------", 10);// Clear date field		
		DWIN_SET_TEXT_FIXED(0x498 + (i * 0x10), "--------", 8);// Clear time field
	}
}
void ShowFirstErrPage(){
	ShowErrorsPage(currentErrPage=0);
	DWIN_GO_PAGE(8);
}
void ShowNextErrPage(){
	if(currentErrPage<2)ShowErrorsPage(++currentErrPage);
}
void ShowPrevErrPage(){
	if(currentErrPage>0)ShowErrorsPage(--currentErrPage);
}
////////////////////
void EPRM_PutUnitID(){
	ee_write_array16(EEPROM_UNIT_ID_START_ADDR, rowTypeUnit,MAX_ROWS);
}
void EPRM_GetUnitID(){
	ee_read_array16(EEPROM_UNIT_ID_START_ADDR, rowTypeUnit,MAX_ROWS);
}

////////////////*** RFID ***///////////
void saveUserRFID() {
	uint16_t addr ;	
	if (Edit_USER_Name.ndx < TOTAL_USERS) {
		addr = START_ADDR + (Edit_USER_Name.ndx * USER_SIZE);
		ee_write_array(addr, (uint8_t*)&Edit_USER_Name, USER_SIZE);
	}
}
void loadUserRFID() {
	uint16_t addr ;
	if (Edit_USER_Name.ndx < TOTAL_USERS) {
		addr = START_ADDR + (Edit_USER_Name.ndx * USER_SIZE);
		ee_read_array(addr, (uint8_t*)&Edit_USER_Name, USER_SIZE);
	}	
}
void load_page(uint8_t page_number) {
	if (page_number >= TOTAL_PAGES) return;	
	Edit_USER_Name.pg=page_number;
	uint16_t start_addr = START_ADDR + (page_number * PAGE_SIZE);	
	for (uint8_t i = 0; i < USERS_PER_PAGE; i++) {
		ee_read_array(start_addr + (i * USER_SIZE), (uint8_t*)&Edit_USER_Name, USER_SIZE);
		uint16_t DWIN_addr=0x300+page_number*0x50+0x10*i ;
		DWIN_SET_TEXT_FIXED(DWIN_addr, Edit_USER_Name.name, 30);
	}
	DWIN_GO_PAGE(13+Edit_USER_Name.pg);
}
void init_eeprom_users(void) {
	Edit_USER_Name.rfid = 0;
	memset(Edit_USER_Name.name, 0, 25);
	strncpy(Edit_USER_Name.name, "ABCDE  NN1234567890122335566", sizeof(Edit_USER_Name.name) - 1);
	
	for (uint8_t i = 0; i < TOTAL_USERS; i++) {
		Edit_USER_Name.ndx=i;
		Edit_USER_Name.rfid = 10234*i+334;
		saveUserRFID();
	}
}

void loadRFIDs(void) {// Function to load only RFID numbers from EEPROM
	uint16_t addr = START_ADDR;  // Start address of EEPROM
	
	for (uint8_t i = 0; i < TOTAL_USERS; i++) {
		// Read only the uint32_t (RFID) from EEPROM
		// Skip the 25-byte name field
		ee_read_array(addr, (uint8_t*)&userRFIDs[i], sizeof(uint32_t));
		printLongLn(userRFIDs[i]);
		// Move to next user position (skip the 25-byte name)
		addr += USER_SIZE;  // USER_SIZE = 29 bytes (4 + 25)
	}
}

ISR(USART2_UDRE_vect) {
	// Check if there are still bytes left to send
	if (ESP_TxIndex < ESP_TxLength) {
		// Move the next byte into the Hardware Transmit Buffer Register
		UDR2 = ESP_TxBuffer[ESP_TxIndex++];
		} else {
		// Transmission complete: Disable the Data Register Empty Interrupt
		UCSR2B &= ~(1 << UDRIE2);
	}
}