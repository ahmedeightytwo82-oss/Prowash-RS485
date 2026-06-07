Rx__Frame rx_frame;
uint8_t tx_frame[TX_MAX_BYTES];
uint8_t* tx_buffer=(byte*)(void*)&tx_frame;
byte* rx_buffer=(byte*)(void*)&rx_frame;
volatile uint8_t rx_index = 0, frame_ready = 0;
FrameState_t frame_state =FRAME_WAIT_HEADER1;
byte MyMode=ST_IDEAL,SendFlage,length_to_send,myAddr=33,myState=0;
RACK_payload rackReading;
byte dipSWPins[]={27,26,24,25,  28,29,30,31};
long myReading ;
uint32_t SendTimer,rx_start_time = 0;
const int NUM_CHANNELS = 4;
const int ledPins[NUM_CHANNELS] = {14,13,12,11};
long minLoadRawV[NUM_CHANNELS] = {8388608 ,8808038, 8508038, 8408038};
long maxLoadRawV[NUM_CHANNELS] = {14260633,16735272,16165272,15975272};
long loadRawV[NUM_CHANNELS];
int weightPercent[NUM_CHANNELS];   // 0..10000
int aLoad[NUM_CHANNELS],bLoad[NUM_CHANNELS],cLoad[NUM_CHANNELS];
int DiffStart[NUM_CHANNELS];
int DiffEnd[NUM_CHANNELS];
byte calbIndex = 0;     
long minVal = 0;
unsigned long blinkTimer = 0;
const int blinkInterval = 200;

class PushButton {
  private:
    byte pin;
    byte state;
    byte lastState;

  public:
    PushButton(byte p) {
      pin = p;
      pinMode(pin, INPUT_PULLUP); // assuming active LOW
      state = 0;
      lastState = 0;
    }
    byte Press() {
      lastState = state;
      state = !digitalRead(pin); // active LOW button
      return (state && !lastState);
    }
};
PushButton EndSessionPb (EndSessionPin);
PushButton lockPb (lockPin);
PushButton NextPb (NextPin);
PushButton SetPb (SetPin);

HX711 scale1(17, 18);		//HX711( dout, pd_sck,  gain = 128);
HX711 scale2(16, 15);


