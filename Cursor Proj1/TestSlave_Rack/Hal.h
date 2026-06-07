// Enable or disable debug
#define serialDBG

void debug(byte type, int val) {
  #ifdef serialDBG
    Serial.println();
    switch(type){
      case 0: Serial.print(F("Type 0 "));break;
      case 1: Serial.print(F("Type 1 "));break;
    }

    Serial.println(val);
  #endif
 }

void debug(byte type, const __FlashStringHelper *str) {
  #ifdef serialDBG
    Serial.println();
    switch(type){
      case 0: Serial.print(F("Type 0 "));break;
      case 1: Serial.print(F("Type 1 "));break;
    }
    Serial.println(str);
  #endif
 }

void ioInit(){
  Serial.begin(9600);
  Serial.println("Test Slave");
  for(byte i=0;i<8;i++) pinMode(dipSWPins[i],INPUT_PULLUP);
  for(int i=0;i<NUM_CHANNELS;i++)pinMode(ledPins[i],OUTPUT);

  pinMode(BuzPin,OUTPUT);
  pinMode(lockOutPin,OUTPUT);
  pinMode(BuzzerPin,OUTPUT);
  pinMode(RE_Pin,OUTPUT);
  digitalWrite(RE_Pin,0);

  Buzzer(200);

 }
void Buzzer(int t){
  digitalWrite(BuzzerPin,1);
  delay(t);
  digitalWrite(BuzzerPin,0);
 }
 void Buzzer(int t,byte n){
  for(byte i=0;i<n;i++) {
    Buzzer(t);
    delay(t);
  }
 }
uint8_t process_rx_byte(void){
  if(Serial.available() == 0) return 0;
  uint8_t data = Serial.read();
  //90 165 2 32 0 0 0 238 
  //Serial.print(data);Serial.print(" ");
  //if(data == FRAME_END)Serial.println();
  switch(frame_state){
    case FRAME_WAIT_HEADER1:
      if(data == FRAME_HEADER1){
        rx_index = 0;
        rx_buffer[rx_index++] = data;
        rx_start_time = millis();
        frame_state = FRAME_WAIT_HEADER2;
      }
    break;
    case FRAME_WAIT_HEADER2:
      if(data == FRAME_HEADER2){
          rx_buffer[rx_index++] = data;
          frame_state = FRAME_RECEIVE;
      } else {
          frame_state = FRAME_WAIT_HEADER1;
      }
     break;
    case FRAME_RECEIVE:
      // Timeout protection
      if((millis() - rx_start_time) > RX_TIMEOUT_MS){
        frame_state = FRAME_WAIT_HEADER1;
        rx_index = 0;
        break;
       }
      if(rx_index < RX_MAX_BYTES){
          rx_buffer[rx_index++] = data;
       } else {
          // overflow protection
          frame_state = FRAME_WAIT_HEADER1;
          rx_index = 0;
          break;
       }
      if(data == FRAME_END){
          frame_ready = 1;
          frame_state = FRAME_WAIT_HEADER1;
          //Serial.println();
          return 1;
       }
     break;
   }
  return 0;
 }
byte readDip(){
  byte v=0;
  for(byte i=0;i<8;i++) bitWrite(v,i,!digitalRead(dipSWPins[i]));
  return v;
 }
void readID(){
  static long Timer =0;
  static byte oldID=0;
  if((millis()-Timer)>=1000){
    Timer=millis();
    myAddr=readDip();
    if(myAddr!=oldID) {
      Serial.print(F("myAddr "));
      Serial.println(myAddr);
    }
    oldID=myAddr;
  }
  
 }


long readCell(byte n){
    if(n>=NUM_CHANNELS) return 0 ;
  switch(n){
    case 0:
      scale1.set_gain(32);
      return scale1.read();
    break;
    case 1:
      scale1.set_gain(128);
      return scale1.read();
    break;

    case 2:
      scale2.set_gain(128);//scale2
      return scale2.read();
    break;
    case 3:
      scale2.set_gain(32);
      return scale2.read();
    break;
  }
 } 
long readLoad(byte i){
  if(i>=NUM_CHANNELS) return 0 ;
  long val = readCell(i);
  loadRawV[i]=val;
  if (val<= minLoadRawV[i]) return -1;
  else if (val >= maxLoadRawV[i]) return 10000;
  else {
    float pr=1.00*(val-minLoadRawV[i]);
    pr=pr/(maxLoadRawV[i]-minLoadRawV[i]);
    pr=pr*10000;
    return pr;
    }
  return 0;
 }
void showCurrentLoads(){
  for (int i = 1; i <= NUM_CHANNELS; i++) {
    Serial.print("CH");
    Serial.print(i);
    Serial.print(" = ");
    Serial.println(weightPercent[i-1]);
  }
}
void showMinMax(){
  for (int i = 0; i <NUM_CHANNELS; i++) {
    Serial.print(minLoadRawV[i]);
    Serial.print("  ");
    Serial.println(maxLoadRawV[i]);
  }
  
}
void blinkLed(byte i , byte n){
  for(int j=0;j<n;j++){ // blink n times
    digitalWrite(ledPins[i], LOW);
    delay(200);
    digitalWrite(ledPins[i], HIGH);
    delay(200);
  }  
}
void toggleLed(byte led ){
  digitalWrite(led,!digitalRead(led));
 }


void check_frame(){ 
  // for(byte i=0;i<RX_MAX_BYTES;i++){
  //   Serial.print(rx_buffer[i],HEX);
  //   Serial.print(" ");
  //  }
  // Serial.println();
  if(rx_frame.addr!=myAddr) return ;  

  if(rx_frame.CMD==CMD_START&&MyMode==ST_IDEAL){ 
    goRun();
    uint8_t length = Build_Frame( myAddr,CMD_POLL, &MyMode,  1, tx_buffer);    
  }
  if(rx_frame.CMD==CMD_END&&MyMode==ST_RUN||SendFlage==1){
    SendFlage=0; 
    for(byte i=0;i<NUM_CHANNELS;i++){
      rackReading.racks[i]  =  DiffStart[i];
      rackReading.racks[i+4]=  DiffEnd[i];    
    }

    uint8_t length = Build_Frame (myAddr,CMD_END, &rackReading, sizeof(RACK_payload), tx_buffer);  
    SendFrame(length);  
    if(MyMode!=ST_IDEAL)  goIdeal();
  }
  if(rx_frame.CMD==CMD_POLL){  
    uint8_t length = Build_Frame( myAddr,CMD_POLL, &MyMode,  1, tx_buffer);
    // debug(1, F("CMD_POLL"));
    SendFrame(length);  
  }
 }


void SendFrame(uint8_t len){
    //Serial.println(F("SendFrame"));
    digitalWrite(RE_Pin,1);      // enable TX
    delay(20);  // short delay to stabilize line
    for(uint8_t i=0;i<len;i++) Serial.write(tx_buffer[i]);  
    Serial.flush();          // wait until buffer is sent
    delay(7);       // allow line & master to switch to receive
    digitalWrite(RE_Pin,0);      // back to RX
 }

uint16_t calc_crc(uint8_t *buf, uint8_t len){
    uint16_t crc = 0;
    for(uint8_t i=0;i<len;i++) crc += buf[i];
    return crc;
 }
uint8_t Build_Frame(uint8_t unitAddr, uint8_t cmd,void *payload, uint8_t payload_len,uint8_t *tx_buffer){
    uint8_t *p = tx_buffer;
    uint8_t *raw = (uint8_t*)payload;
    // Header
    *p++ = FRAME_H1;
    *p++ = FRAME_H2;
    // Address + Command
    *p++ = unitAddr;
    *p++ = cmd;

    // Payload (generic)
    for(uint8_t i = 0; i < payload_len; i++)      *p++ = raw[i];

    // CRC16 (simple example)
    uint16_t crc = calc_crc(tx_buffer, p - tx_buffer);
    *p++ = (crc >> 8);
    *p++ = (crc & 0xFF);
    // End
    *p++ = FRAME_END;
    // Final frame length
    return (uint8_t)(p - tx_buffer);
 }




/*
*/