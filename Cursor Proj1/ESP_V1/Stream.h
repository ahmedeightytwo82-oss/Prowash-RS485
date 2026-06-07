#include <stdint.h>
bool ParseFrameByte(uint8_t rxByte);

void HandleSerial2(){
    while(Serial2.available())    {
        uint8_t byte = Serial2.read();
        // Serial.print("0x");
        // if(byte < 0x10) Serial.print("0");
        // Serial.print(byte, HEX);
        // Serial.print(' ');

        ParseFrameByte(byte);
    }
}

#define FRAME_HEADER1   0x5A
#define FRAME_HEADER2   0xA5
#define FRAME_END       0xEE

#define PAYLOAD_BUFFER_SIZE  50 
typedef enum {
    FRAME_WAIT_HEADER1,
    FRAME_WAIT_HEADER2,
    FRAME_READ_TYPE,      
    FRAME_READ_LEN,
    FRAME_READ_PAYLOAD=4,
    FRAME_READ_CRC_L,
    FRAME_READ_CRC_H,
    FRAME_WAIT_END
} FrameStep_t;
typedef struct __attribute__((packed)) {
    uint8_t  type;
    uint8_t  len;
    uint16_t crc;
} FrameHeader_t;
bool frameReady = false;
FrameHeader_t currentHeader;
uint8_t step = FRAME_WAIT_HEADER1;
uint8_t  payloadBuffer[PAYLOAD_BUFFER_SIZE];
uint8_t  payloadIndex = 0;
uint8_t  payloadLength = 0;
uint16_t receivedCRC = 0;

uint16_t ESP_CRC16(const uint8_t* data, uint16_t len){
    uint16_t crc = 0xFFFF;

    for(uint16_t i = 0; i < len; i++) {

        crc ^= data[i];

        for(uint8_t j = 0; j < 8; j++) {

            if(crc & 1)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc >>= 1;
        }
    }

    return crc;
 }


bool ParseFrameByte(uint8_t rxByte){
    frameReady = false;
    switch(step) {
        case FRAME_WAIT_HEADER1:
            if(rxByte == FRAME_HEADER1) step = FRAME_WAIT_HEADER2;
            break;
        case FRAME_WAIT_HEADER2:

            if(rxByte == FRAME_HEADER2) step = FRAME_READ_TYPE;
            else if(rxByte == FRAME_HEADER1)   step = FRAME_WAIT_HEADER2;
            else step = FRAME_WAIT_HEADER1;
            break;
        case FRAME_READ_TYPE:
            currentHeader.type = rxByte;
            payloadBuffer[0] = rxByte;
            step = FRAME_READ_LEN;
            break;
        case FRAME_READ_LEN:
            currentHeader.len = rxByte;
            payloadBuffer[1] = rxByte;
            // LEN = PAYLOAD + CRC16(2) + END(1)
            if(currentHeader.len < 3){
                step = FRAME_WAIT_HEADER1;
                break;
                }
            payloadLength = currentHeader.len - 3;
            if(payloadLength > PAYLOAD_BUFFER_SIZE){
                step = FRAME_WAIT_HEADER1;
                break;
                }
            payloadIndex = 0;
            if(payloadLength == 0) step = FRAME_READ_CRC_L;
            else step = FRAME_READ_PAYLOAD;
            break;
        case FRAME_READ_PAYLOAD:
            payloadBuffer[payloadIndex + 2] = rxByte;
            if(++payloadIndex >= payloadLength) step = FRAME_READ_CRC_L;
            break;
        case FRAME_READ_CRC_L:
            receivedCRC = rxByte;
            step = FRAME_READ_CRC_H;
            break;
        case FRAME_READ_CRC_H:
            receivedCRC |= ((uint16_t)rxByte << 8);
            step = FRAME_WAIT_END;
            break;
        case FRAME_WAIT_END:
            if(rxByte == FRAME_END) {
                uint8_t crcBuffer[PAYLOAD_BUFFER_SIZE + 2];
                crcBuffer[0] = currentHeader.type;
                crcBuffer[1] = currentHeader.len;
                memcpy(&crcBuffer[2], payloadBuffer, payloadLength);
                uint16_t calculatedCRC = ESP_CRC16(payloadBuffer, payloadLength + 2);
                //if(calculatedCRC == receivedCRC){
                    frameReady = true;
                    FrameTypeHandle(currentHeader.type, &payloadBuffer[2], payloadLength );
                // }
             }
            step = FRAME_WAIT_HEADER1;

         break;
    }
    
    return frameReady;
 }
//