void ioInit(){
  Serial.begin(9600);
  RS485_Serial.begin(9600);
  Serial.println("Test Slave");

  for(byte i=0;i<8;i++) pinMode(dipSWPins[i],INPUT_PULLUP);
  pinMode(flowPin,INPUT_PULLUP);
  pinMode(PressuerPin,INPUT_PULLUP);
  pinMode(currentPin,INPUT_PULLUP);
  pinMode(keyPin,INPUT_PULLUP);

  pinMode(Out1Pin,OUTPUT);
  pinMode(Out2Pin,OUTPUT);
  pinMode(LedPin,OUTPUT);
  pinMode(BuzPin,OUTPUT);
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
  if(RS485_Serial.available() == 0) return 0;
  uint8_t data = RS485_Serial.read();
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
    myID=readDip();
    if(myID!=oldID) {
      Serial.print(F("myID "));
      Serial.println(myID);
    }
    oldID=myID;
  }
  
 }
void readFlowMeter(){
  static byte OldState =0;
  byte NewState=!digitalRead(flowPin);
  if(!OldState&&NewState){
    myReading++;
    Serial.print(F("flow "));   Serial.println(myReading);
  }  
  OldState=NewState;
 }
void readCurrent(){
  static long Timer =0;
  if((millis()-Timer)>=100){
    Timer=millis();
    if(analogRead(currentPin)>minCurrent){
      myReading++;
      Serial.print(F("current "));     Serial.println(myReading);
    }
   
  }  
 }
void readPressuer(){
  static long Timer =0;
  if((millis()-Timer)>=100){
    Timer=millis();
    if(!digitalRead(PressuerPin)){
      myReading++;
      Serial.print(F("Pressuer "));     Serial.println(myReading);
    }
    
  }
 }
void goIdeal(){
  digitalWrite(Out1Pin,0);
  digitalWrite(Out2Pin,0);
  digitalWrite(LedPin,0);
  Serial.println(F("Stop!!!"));
  MyMode=ST_IDEAL;
    
  Serial.print(F("Total: ")); Serial.println(myReading); 
  Buzzer(200);  
 }
void goRun(){
  Serial.println(F("ST_RUN"));
  myReading=0;
  MyMode=ST_RUN;
  digitalWrite(Out1Pin,1);
  digitalWrite(Out2Pin,1);
  digitalWrite(LedPin,1);
  Buzzer(200);
}
void controlSensor(){
  switch(MyMode){
    case ST_IDEAL://wait start command
      readID();
    break;
    case ST_RUN:
      switch(myID>>4){
        case 1: readFlowMeter();  break;
        case 2: readCurrent();    break;
        case 3: readPressuer();      break;
      }
      if(!digitalRead(keyPin)){
        SendFlage=1;
        goIdeal();    
      }
    break;
  }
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
    int* rPtr =(int*)(void*)&myReading;
    sns.sensors[0] = rPtr[0];
    sns.sensors[1] = rPtr[1];
    uint8_t length = Build_Frame( myAddr, CMD_END, &sns, sizeof(SNS_payload), tx_buffer);  
    SendFrame(length);  
    if(MyMode!=ST_IDEAL)  goIdeal();
  }
  if(rx_frame.CMD==CMD_POLL){  
    uint8_t length = Build_Frame( myAddr,CMD_POLL, &MyMode,  1, tx_buffer);
    //Serial.println(F("CMD_POLL"));  
    SendFrame(length);  
  }
 }


void SendFrame(uint8_t len){
    //Serial.println(F("SendFrame"));
    digitalWrite(RE_Pin,1);      // enable TX
    delay(20);  // short delay to stabilize line
    for(uint8_t i=0;i<len;i++) RS485_Serial.write(tx_buffer[i]);  //  RS485_Serial.write(tx_buffer[i]);
    RS485_Serial.flush();          // wait until buffer is sent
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