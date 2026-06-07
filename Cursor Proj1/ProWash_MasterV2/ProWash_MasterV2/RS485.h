#ifndef RS485_H_
#define RS485_H_
#include "Config.h"
#define MAX_UNITS 30 
#define FrmEnd 0xEE
#define MIN_FRAME_LEN 8  // HEADER+LEN+ADD+CMD+CRC(2)+END
#define RS485_TX_MODE()  (RS485_DE_PORT |=  (1<<RS485_DE_PIN))
#define RS485_RX_MODE()  (RS485_DE_PORT &= ~(1<<RS485_DE_PIN))
typedef enum {
	FSM_IDLE = 0,
	FSM_EN_TX,
	FSM_SEND_FRAME,
	FSM_WAIT_TX_COMPLETE,
	FSM_EN_RX,
	FSM_RECEIVE_FRAME,
	FSM_PROCESS_FRAME
} fsm_state_t;
void Build_Frame(uint8_t ID, uint8_t cmd,volatile  uint8_t *tx_buffer, uint8_t *_len);
void Prepare_Next_Frame(void);
void FramTX_RX();
void FramTX_RX_Task(void);
ISR(USART1_UDRE_vect);
ISR(USART1_RX_vect);
void timer0_init(void);

#endif /* RS485_H_ */