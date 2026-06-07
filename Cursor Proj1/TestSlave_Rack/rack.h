void lockControl(){
  static byte lockState=0;
  static long lockTimer ;
  if(lockPb.Press()){
    lockState=1;
     digitalWrite(lockOutPin, 1);
     lockTimer=millis();
  }
  if(lockState){
    if((millis()-lockTimer)>=5000){
      lockState=0;
      digitalWrite(lockOutPin, 0);
    }
  }
 }

void goIdeal(){
  // digitalWrite(Out1Pin,0);
  // digitalWrite(Out2Pin,0);
  // digitalWrite(LedPin,0);
  Serial.println(F("Stop!!!"));
  MyMode=ST_IDEAL;
    
  Serial.print(F("Total: ")); Serial.println(myReading); 
  Buzzer(200);  
 }
void goRun(){
  Serial.println(F("ST_RUN"));
  myReading=0;
  MyMode=ST_RUN;
  // digitalWrite(Out1Pin,1);
  // digitalWrite(Out2Pin,1);
  // digitalWrite(LedPin,1);  
  for(int i=0;i<NUM_CHANNELS;i++)  digitalWrite(ledPins[i], 1);
  for(int i=0;i<NUM_CHANNELS;i++){  
    bLoad[i] =readLoad(i);
    if(bLoad[i] < 0)blinkLed(i,3);
  }
  Buzzer(200);

}
void GoCalibration() {
  Serial.println(F("ST_Calb!!!"));
  MyMode=ST_Calb;
  calbIndex = 0;             // start from first cell
  minVal = readCell(calbIndex); 
  blinkTimer=millis();
  delay(2000);
 }
void doIdeal(){
  readID();
  if(SetPb.Press())GoCalibration();
}
void doRun(){
  lockControl();
  if(EndSessionPb.Press()){
        SendFlage=1;
        for(int i=0;i<NUM_CHANNELS;i++)  cLoad[i] = readLoad(i); 
        // Calculate differences
        for(int i=0;i<NUM_CHANNELS;i++){
          DiffStart[i] = aLoad[i] - bLoad[i];
          DiffEnd[i]   = bLoad[i] - cLoad[i];

          // Send data via Serial
          Serial.print("L");
          Serial.print(i+1);
          Serial.print(": DiffStart=");
          Serial.print(DiffStart[i]);
          Serial.print(" DiffEnd=");
          Serial.println(DiffEnd[i]);

          // Prepare for next session
          aLoad[i] = cLoad[i];
        }
        goIdeal();    
      }
      

}
void DoCALB_MODE(){  
  if(millis() - blinkTimer >= blinkInterval){
      toggleLed(ledPins[calbIndex]);  
      blinkTimer = millis();
    }
  if(NextPb.Press()){     
      digitalWrite(ledPins[calbIndex],0);      
      calbIndex++;  
       Buzzer(200); 
      minVal = readCell(calbIndex); 
              
   }
  if(SetPb.Press()){       
      digitalWrite(ledPins[calbIndex],0);
      Serial.println(minVal);
      minLoadRawV[calbIndex] = minVal;
      maxLoadRawV[calbIndex] = readCell(calbIndex);
      calbIndex++;   
       Buzzer(200); 
      minVal = readCell(calbIndex);  
             
   }  
  if(calbIndex >= NUM_CHANNELS){
          goIdeal();
          Buzzer(200); 
          showMinMax();
      } 
  }
void controlRack(){
  switch(MyMode){
    case ST_IDEAL :doIdeal();       break;
    case ST_RUN   :doRun();         break;
    case ST_Calb  :DoCALB_MODE();   break;
  }
 }


