#include "define.h"
#include "variable.h"
#include "hal.h"

void setup() {
  Serial.begin(9600);
  Serial.println(F("Sensor Board"));
  Serial.println(__DATE__);
  ioInit();
}

void loop() {  
  readRS485();
  controlSensor();
  delay(1);
}
