#ifndef FRAME_H
#define FRAME_H
#define OWNER_NAME_LEN 24 
enum FrameType_t{
    FRAME_NONE              = 0x00,

    FRAME_SHIFT_START       = 0x01, // بداية وردية
    FRAME_CAR_REGISTER      = 0x02, // تعريف سيارة داخل وردية
    FRAME_SESSION           = 0x03, // جلسة وحدة (بداية+نهاية)
    FRAME_CAR_CONSUMPTION   = 0x04, // سجل استهلاك سيارة
    FRAME_SHIFT_END         = 0x05, // نهاية وردية

 } ;
typedef struct __attribute__((packed)) {
	uint8_t letter[4];
	uint16_t number;
 } carId_t;
typedef struct __attribute__((packed)) {	
	carId_t carID;          //local number
	char ownerName[OWNER_NAME_LEN + 1];  // 24 chars + null terminator
	uint32_t mobile;                   // 4-byte binary from master; text only in JSON
 } CarPayload_t;
CarPayload_t * carsTable = nullptr; 
CarPayload_t defaultCar = {0};
CarPayload_t* getCar(uint16_t shiftID, uint8_t carID,uint8_t maxCar=5) {
    if (carID>=maxCar||!carsTable) return &defaultCar;
    return &carsTable[carID];
 }
//CarConsumptionPayload_t
typedef struct  __attribute__((packed)){
    uint32_t dateOffset;        //2B covert to string date epoch "2026-01-01 00:00:00"
    carId_t  carID;             //5B ESP get plate for this id and shift id "ا ك ت 776"
    uint8_t  managerID;         //1B
    uint16_t totalTime;         //2B
    uint16_t waterUsed;         //2B
    uint16_t airUsed;           //2B
    uint16_t electricalUsed;    //2B
    uint16_t chemicalUsed[5];   //10B
    uint16_t poleshUsed[4];     //8B 
    uint16_t ppf_body;          //2B
    uint16_t ppf_glass;         //2B all 
 } CarConsumptionPayload_t;
//timeStampsPayload_t
typedef struct __attribute__((packed)) {
	uint16_t sessionID;
    uint8_t uintID;
	carId_t carID;
	uint8_t operatorID;
	uint32_t startTime;
	uint16_t sessionTime;//end Time= startTime+sessionTime to Server
	uint16_t data[8];	
 } timeStampsPayload_t;
//EventPayload_t
typedef struct __attribute__((packed)) {
	uint16_t id;
	uint32_t date;     // epoch or offset
	uint32_t time;     // seconds or HHMMSS encoded
	uint8_t  u_id;
 } EventPayload_t;
#endif // FRAME_H