/* ================== SYSTEM CONSTANTS ================== */

// EEPROM
#define MAX_Payload_Num 	4
#define EEPROM_SIZE      16384

// Tables
#define TABLE_BASE       0x0200
#define TABLE_SIZE       12000      // bytes
#define RECORD_SIZE      8

// Meta addresses
#define META_WRITE_PTR   0x0000
#define META_SEND_PTR    0x0002

// Batch
#define MAX_BATCH        20
#define SEND_INTERVAL    30000      // ms

/* ================== SYSTEM STATE ================== */

enum SysState {
  ST_BOOT,
  ST_WIFI_CONNECT,
  ST_IDLE,
  ST_RX_MASTER,
  ST_STORE_RECORD,
  ST_SEND_BATCH
};
///////////////
typedef enum {
	FRAME_OPEN_SESSION=0,
	FRAME_END_SESSION=1,
	FRAME_CarRecord=2,
	FRAME_Consumption=3,
	FRAME_Event=4,
	FRAME_ACKn,
	FRAME_ERRO,
	FRAME_PING
}FrameTypes;


/* ================== HELPERS ================== */

void FrameTypeHandle(uint8_t type, uint8_t* payload, uint8_t payloadLength);
void jsonInit();
char* convertCarRecord(void* rec, char* buf);

void processUpload();
void uploadSessionRecord(uint16_t index);

void saveSiteConfig(uint8_t id);