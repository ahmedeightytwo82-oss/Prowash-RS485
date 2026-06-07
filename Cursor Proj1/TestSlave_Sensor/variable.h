Rx__Frame rx_frame;
uint8_t tx_frame[TX_MAX_BYTES];
uint8_t* tx_buffer=(byte*)(void*)&tx_frame;
byte* rx_buffer=(byte*)(void*)&rx_frame;
uint8_t myAddr=33;
SoftwareSerial RS485_Serial(9,7);
volatile uint8_t rx_index = 0, frame_ready = 0;

FrameState_t frame_state =FRAME_WAIT_HEADER1;
byte MyMode=ST_IDEAL,SendFlage,length_to_send;
long SendTimer ;
SNS_payload sns;
byte dipSWPins[]={A4,A3,A2,A1,  13,12,11,10};
byte myID=1,myState=0;
long myReading ;
//volatile uint8_t rx_buffer[RX_MAX_BYTES];


uint32_t rx_start_time = 0;



