
#include <WiFi.h>
#include <WiFiClient.h>
#include <HTTPClient.h>

#include "define.h"
#include "db_EEPROM_N.h"
#include "Paylod.h"
#include "Stream.h"


#include "Variable.h"
#include "Json.h"
#include "Hal.h"
#include "SendTask.h"



void setup() {
  initHW();

  


  while(0){
    processUpload();//back to notes 2 in notes.h
   }  
 

 Serial.println("ready reciving");
}
void loop() {
  HandleSerial2(); 
  processUpload();
}
