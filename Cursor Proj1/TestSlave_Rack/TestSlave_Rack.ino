/*
sensore : send qty 2B,Time 2B=4B
Rack send : 5 X(load diff1 2B + load Diff2 2B) = 20B
*/
#include <HX711.h>
#include <SoftwareSerial.h>
#include "define.h"
#include "variable.h"
#include "Hal.h"
#include "rack.h"
byte readSW(){
  pinMode(15,INPUT_PULLUP);
  delay(1);
  byte v=digitalRead(15);
  pinMode(15,OUTPUT);
  return v;
}
 
void setup() {
  ioInit();
  debug(1, F("abc"));
  goIdeal();
  SetPb.Press();
  // while(1){
  //   Serial.println(readCell(2));
  //   Serial.println(readSW());
  //   delay(500);
  // }
 }

void loop() {
  if(process_rx_byte())check_frame();
  controlRack() ;
}
