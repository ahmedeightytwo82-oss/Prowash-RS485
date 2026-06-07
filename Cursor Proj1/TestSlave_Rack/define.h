#define serialDBG



#define EndSessionPin  	6   
#define lockPin      		19
#define NextPin        	20
#define SetPin        	21

#define BuzPin         	10

#define lockOutPin     	1



#define Out1Pin       1
#define Out2Pin       4
#define LedPin        3

#define minCurrent    100


#define TX_MAX_BYTES  	30
#define RX_MAX_BYTES  	8
#define RX_TIMEOUT_MS  	15
#define FRAME_HEADER1 	0x5A
#define FRAME_H1      	0x5A
#define FRAME_HEADER2 	0xA5
#define FRAME_H2      	0xA5
#define FRAME_END     	0xEE   

typedef enum {CMD_POLL = 0,	CMD_START,CMD_END,CMD_ERROR} frmType;
typedef enum {ST_IDEAL = 0,ST_RUN,ST_ERR,ST_Calb} SlaveST;
typedef enum {RE_Pin=5, BuzzerPin=10,}OUT_PINS ;
typedef enum {FRAME_WAIT_HEADER1,FRAME_WAIT_HEADER2,  FRAME_RECEIVE} FrameState_t ;
typedef struct __attribute__((packed)) {uint16_t header;uint8_t addr;uint8_t CMD; } FrameHeader;

typedef struct {//CommFrame
	uint16_t header;       // 2 bytes
	uint8_t  len;					 // 1 byte
	uint8_t  addr;         // 1 byte
	uint8_t  CMD;          // 1 byte	
	uint16_t crc16;        // 2 bytes
	uint8_t  end;          // 1 byte
 } Rx__Frame;


typedef struct { int sensors[2];} SNS_payload;
typedef struct { int racks[8];  } RACK_payload;
typedef struct { int errors[5]; } ERR_payload;

void check_frame();
byte BufferAvailable();
byte BufferRead();
uint8_t process_rx_byte();
uint8_t Build_Frame(uint8_t unitAddr, uint8_t cmd,void *payload, uint8_t payload_len,uint8_t *tx_buffer);
void sendRs485Byte(byte d);
void SendFrame(uint8_t len);
void Buzzer(int t);
void goIdeal();

void lockControl();
void StartSession() ;
void EndSession() ;
void toggleLed(byte led );
void GoCalibration();
void DoSTANDBY();
void DoIN_SESSION();
void DoCALB_MODE();


void goRun();
void goIdeal();
