void ioInit(){
  for(byte i=0;i<8;i++) pinMode(dipSWPins[i],INPUT_PULLUP);
  pinMode(flowPin,INPUT_PULLUP);
  pinMode(PressuerPin,INPUT_PULLUP);
  pinMode(currentPin,INPUT_PULLUP);
  pinMode(keyPin,INPUT_PULLUP);

  pinMode(Out1Pin,OUTPUT);
  pinMode(Out2Pin,OUTPUT);
  pinMode(LedPin,OUTPUT);
  pinMode(BuzPin,OUTPUT);

}
void buzzer(int dl){
  digitalWrite(BuzPin,1);
  delay(dl);
  digitalWrite(BuzPin,0);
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
void readRS485(){
  if(Serial.available()>0){
    if(Serial.read()=='A'){
      Serial.println(F("Start Sensing "));
      myReading=0;
      myState=1;
      digitalWrite(Out1Pin,1);
      digitalWrite(Out2Pin,1);
      digitalWrite(LedPin,1);
      buzzer(200);
    }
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
void controlSensor(){
  switch(myState){
    case 0://wait start command
      readID();
    break;
    case 1:
      switch(myID>>4){
        case 1: readFlowMeter();  break;
        case 2: readCurrent();    break;
        case 3: readPressuer();      break;
      }
      if(!digitalRead(keyPin)){
        digitalWrite(Out1Pin,0);
        digitalWrite(Out2Pin,0);
        digitalWrite(LedPin,0);
        Serial.println(F("Stop!!!"));
        myState=0;
        Serial.print(F("Total: ")); Serial.println(myReading); 
        buzzer(200);       
      }
    break;
  }
}


