#include "RS485.h"

volatile fsm_state_t fsm_txrx = FSM_IDLE;
volatile uint16_t timer0_ticks = 0,tick_1ms=0;
volatile uint8_t tx_index=0,frame_ready =0,rx_index ; 
#define DBG_BUF_SIZE 64

volatile uint8_t dbg_rx_buf[DBG_BUF_SIZE];
volatile uint8_t dbg_rx_wr = 0;

void Debug_Print_RX(void){
	static uint8_t last = 0;
	static uint32_t dbgTimer=0;
	if(g_millis-dbgTimer>10){
		dbgTimer=g_millis;
		while(last != dbg_rx_wr){
			UART_SendInt(0,dbg_rx_buf[last]);
			UART_SendString(0," ");
			last++;
			if(last >= DBG_BUF_SIZE) last = 0;
		}
	}

	
}


void Build_Frame(uint8_t ID, uint8_t cmd,volatile  uint8_t *tx_buff, uint8_t *_len){
	uint8_t index = 0;

	// 1. Header1
	tx_buff[index++] = 0x5A;
	// 2. Header1
	tx_buff[index++] = 0xA5;

	// 3. Length (ADD + CMD = 2)
	tx_buff[index++] = 2;

	// 4. ADD
	tx_buff[index++] = ID;

	// 5. CMD
	tx_buff[index++] = cmd;

	// 6. CRC
	uint16_t crc = 0;//calc_crc16(tx_buff, index); 
	tx_buff[index++] = (uint8_t)(crc >> 8);
	tx_buff[index++] = (uint8_t)(crc & 0xFF);

	// 8. End
	tx_buff[index++] = FrmEnd;

	*_len = index;
}
void Prepare_Next_Frame(void){
	
	static uint8_t lastUnit = 0;
	uint8_t unitID;
	uint8_t cmd = CMD_POLL; // default
	// Find next non-zero unit address
	for(uint8_t i = 0; i < MAX_UNITS; i++){
		unitID = unitAdd[lastUnit];
		if(unitID != 0) break; // found valid unit
		lastUnit = (lastUnit + 1) % MAX_UNITS; // move to next
	}
	
	// Determine command based on flags
	if(getStartFlages(lastUnit))       cmd = CMD_START;
	else if(getEndFlages(lastUnit))    cmd = CMD_END;
	else                               cmd = CMD_POLL;
	clearStartFlages(lastUnit);
	clearEndFlages(lastUnit);
	// Build frame for this unit
	Build_Frame(unitID, cmd, tx_buffer, &length_to_send);

	// Move to next index for next call
	lastUnit = (lastUnit + 1) % MAX_UNITS;
}
void FramTX_RX_Task(void){
	if(!tick_1ms) return;
	tick_1ms = 0;

	switch(fsm_txrx){
		case FSM_IDLE:
		timer0_ticks = 0;
		RS485_TX_MODE();
		Prepare_Next_Frame();
		fsm_txrx = FSM_EN_TX;
		break;

		case FSM_EN_TX:
		if(timer0_ticks >= 2) {   // 2 ms
			timer0_ticks = 0;
			tx_index = 0;
			UCSR1B |= (1 << UDRIE1);
			fsm_txrx = FSM_SEND_FRAME;
		}
		break;

		case FSM_SEND_FRAME:
		if(tx_index >= length_to_send) {
			UCSR1B &= ~(1 << UDRIE1);
			timer0_ticks = 0;
			fsm_txrx = FSM_WAIT_TX_COMPLETE;
			
		}
		break;

		case FSM_WAIT_TX_COMPLETE:
		if(timer0_ticks >= 5) {
			timer0_ticks = 0;
			rx_index = 0;
			rx_frameHead = 0;
			RS485_RX_MODE();
			UCSR1B |= (1 << RXCIE1);
			fsm_txrx = FSM_RECEIVE_FRAME;
			
		}
		break;
		case FSM_RECEIVE_FRAME:
		if(frame_ready) {
			fsm_txrx = FSM_PROCESS_FRAME;
			//printLn("FSM_PROCESS_FRAME");
		}
		else if(timer0_ticks >= 50) {
			UCSR1B &= ~(1 << RXCIE1); // stop RX interrupt
			//printIntLn(rx_index);
			//printIntLn(rx_buffer[3]);
			fsm_txrx = FSM_IDLE;
			//printLn("FSM_IDLE");
		}
		break;
		case FSM_PROCESS_FRAME:
		Process_Rx_Frame(rx_buffer, rx_index);
		frame_ready = 0;
		fsm_txrx = FSM_IDLE;
		break;


	}
}
ISR(USART1_UDRE_vect)
{
	if (tx_index < length_to_send) {
		UDR1 = tx_buffer[tx_index++];
		} else {
		UCSR1B &= ~(1 << UDRIE1);
	}
}
// ISR(USART1_RX_vect)
// {
// 	dbg_rx_buf[dbg_rx_wr++] = UDR1;
// 	if(dbg_rx_wr >= DBG_BUF_SIZE) dbg_rx_wr = 0;
// }

ISR(USART1_RX_vect)
{
	uint8_t data = UDR1;

	if(fsm_txrx != FSM_RECEIVE_FRAME) return;

	switch(rx_frameHead)
	{
		case 0: // HEADER1
		if(data == 0x5A){
			rx_index = 0;
			rx_buffer[rx_index++] = data;
			rx_frameHead = 1;
		}
		break;

		case 1: // HEADER2
			if(data == 0xA5){
				rx_buffer[rx_index++] = data;
				rx_frameHead = 2;
				} else {
				rx_frameHead = 0;
				rx_index = 0;
			}
		break;

		case 2: // DATA
		if(rx_index < FRAME_SIZE_MAX){
			rx_buffer[rx_index++] = data;
		}

		if(data == FrmEnd){
			frame_ready = 1;
			UCSR1B &= ~(1 << RXCIE1); // stop RX
		}
		break;
	}
}

void timer0_init(void)
{
	TCCR0A = (1 << WGM01);                 // CTC
	TCCR0B = (1 << CS01) | (1 << CS00);    // prescaler 64
	OCR0A  = 249;
	TCNT0  = 0;
	TIMSK0 = (1 << OCIE0A);
	sei();
}

int mm=0;
ISR(TIMER0_COMPA_vect)
{
	g_millis++;
	timer0_ticks++;
	tick_1ms = 1;
	// 	 if (++mm >= 500) {
	// 		 PINC = (1 << PC7);
	// 		 mm = 0;
	// 	 }

	//FramTX_RX();
}

