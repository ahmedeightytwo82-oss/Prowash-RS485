/*
sensore : send qty 2B,Time 2B=4B
Rack send : 5 X(load diff1 2B + load Diff2 2B) = 20B
*/
#include <SoftwareSerial.h>
#include "define.h"
#include "variable.h"
#include "Hal.h"

 
void setup() {
 ioInit();
  
  
 }

void loop() {
  if(process_rx_byte())check_frame();
  controlSensor();
  // if(MyMode==ST_RUN){
  //   if((millis()-SendTimer)>=10000){
  //     MyMode=ST_IDEAL;
  //     //Buzzer(100,5);
  //     SendFlage=1;
  //   }
  // }
 }
