#include "DWIN.h"
#include "UART.h"
DWIN_Frame_t DWIN;
volatile uint8_t dwin_rx_buffer[DWIN_RX_BUFFER_SIZE];
volatile uint8_t dwin_rx_head = 0;
volatile uint8_t dwin_rx_tail = 0;
EditPlate_Ctxt Plate_Ctxt ;
WIFI_SET_T WIFI_SET={"PASWORD","SSID"} ;
Edit_USER_Name_T Edit_USER_Name={59958,"Shift manger 1",0} ;
//getUserName(),setUserName() from EEPROM

void loadPlate(uint8_t plateIndex){
	for(uint8_t i=0;i<4;i++) EditPlate[i]=ArabicPlates[plateIndex][i];
}
void storePlate(uint8_t plateIndex){
	for(uint8_t i=0;i<4;i++) ArabicPlates[plateIndex][i]=EditPlate[i];
	showPlateOld(plateIndex);
}
void DWIN_Write(uint8_t data){
	while(!(UCSR3A & (1<<UDRE3)));
	UDR3 = data;
	
}
void DWIN_SendBuffer(const uint8_t *buf, uint8_t len)
{
	for(uint8_t i=0;i<len;i++)
	DWIN_Write(buf[i]);
}
void DWIN_SET(uint16_t VP, uint16_t VU)//--- Set 16-bit value ---
{
	uint8_t b[8] = {
		0x5A,0xA5,0x05,0x82,
		(uint8_t)(VP>>8),(uint8_t)VP,
		(uint8_t)(VU>>8),(uint8_t)VU
	};
	DWIN_SendBuffer(b,8);
}

void DWIN_SET_HMS(uint16_t VP, uint8_t H, uint8_t M, uint8_t S){
	uint8_t b[12] = {
		0x5A,0xA5,0x09,0x82,
		(uint8_t)(VP>>8),(uint8_t)VP,
		(uint8_t)(H/10),(uint8_t)(H%10),
		(uint8_t)(M/10),(uint8_t)(M%10),
		(uint8_t)(S/10),(uint8_t)(S%10)
	};
	DWIN_SendBuffer(b,12);
}
void DWIN_SET_LONG(uint16_t VP, uint32_t VU)//--- Set 32-bit long value ---
{
	uint8_t *p = (uint8_t*)&VU;
	uint8_t b[10] = {
		0x5A,0xA5,0x07,0x82,
		(uint8_t)(VP>>8),(uint8_t)VP,
		p[3],p[2],p[1],p[0]
	};
	DWIN_SendBuffer(b,10);
}
void DWIN_SendCurret(uint16_t VP, int16_t *currArr){
	uint8_t *p = (uint8_t*)currArr;
	uint8_t b[34] = {
		0x5A,0xA5,0x1F,0x82,
		(uint8_t)(VP>>8),(uint8_t)VP,
		p[1],p[0], p[3],p[2], p[5],p[4],p[7], p[6],p[9], p[8],p[11],p[10],p[13],p[12],
		p[15],p[14], p[17],p[16], p[19],p[18],p[21], p[20],p[23], p[22],p[25],p[24],p[27],p[26]
	};
	DWIN_SendBuffer(b,34);
}
void DWIN_GO_PAGE(uint16_t PG)
{
	if(DWIN.MyType >= 2)//DMG Screen
	{
		uint8_t b[10] = {
			0x5A,0xA5,0x07,0x82,
			0x00,0x84,0x5A,0x01,
			(uint8_t)(PG>>8),(uint8_t)PG
		};
		DWIN_SendBuffer(b,10);
	}
	else//DMT Screen
	{
		uint8_t b[7] = {
			0x5A,0xA5,0x04,0x80,
			0x03,(uint8_t)(PG>>8),(uint8_t)PG
		};
		DWIN_SendBuffer(b,7);
	}
	DWIN.Page = PG; // Update current page
}
void DWIN_Reg(uint8_t Reg, uint16_t PG)//--- Register ---
{
	uint8_t b[7] = {
		0x5A,0xA5,0x04,0x80,
		Reg,(uint8_t)(PG>>8),(uint8_t)PG
	};
	DWIN_SendBuffer(b,7);
}
void DWIN_SET_TEXT(uint16_t VP, const char *VU, uint8_t SIZ)//--- Send text (fixed length) ---
{
	uint8_t len = 3 + SIZ;
	DWIN_Write(0x5A);
	DWIN_Write(0xA5);
	DWIN_Write(len);
	DWIN_Write(0x82);
	DWIN_Write(VP >> 8);
	DWIN_Write(VP & 0xFF);
	for(uint8_t i=0;i<SIZ;i++)
	DWIN_Write(VU[i]);
}
void DWIN_SET_DateTime(uint16_t VP, const DateTime *dt)
{
	char txt[21];
	txt[20]=0;
	DateToString(dt, txt);
	DWIN_SET_TEXT(VP,txt,19);
	//DWIN_SET_TEXT(VP+5,txt+10,10);
	//printLn(txt);
	
}
void DWIN_SET_TEXT_AUTO(uint16_t VP, const char *VU)//--- Send text (auto length) ---
{
	uint8_t SIZ = 0;
	while(VU[SIZ] && SIZ < 50) SIZ++;
	DWIN_SET_TEXT(VP, VU, SIZ);
}
void DWIN_SET_TEXT_FIXED(uint16_t VP, const char *VU, uint8_t MAX_SIZE){
	//--- Send text with fixed width (pad with spaces or truncate) ---
	uint8_t text_len = 0;
	uint8_t i;
	uint8_t final_size;
	uint8_t len;
	
	// Step 1: Calculate actual text length
	while(VU[text_len] && text_len < MAX_SIZE)
	text_len++;
	
	// Step 2: If text is shorter than MAX_SIZE, we need to send spaces
	// If text is longer, we only send MAX_SIZE characters
	
	final_size = MAX_SIZE;  // We will always send MAX_SIZE characters
	
	// Step 3: Prepare and send the packet
	len = 3 + final_size;  // 3 bytes header + data size
	DWIN_Write(0x5A);
	DWIN_Write(0xA5);
	DWIN_Write(len);
	DWIN_Write(0x82);
	DWIN_Write(VP >> 8);
	DWIN_Write(VP & 0xFF);
	
	// Step 4: Send the text (or part of it)
	for(i = 0; i < final_size; i++)
	{
		if(i < text_len)
		DWIN_Write(VU[i]);  // Send actual character
		else
		DWIN_Write(' ');     // Send space (padding)
	}
}
void DWIN_SET_MOBILE_NUMBER(uint16_t VP, long mobile_num){
	char buffer[12]="           ";
	uint8_t i;
	
	// Store as: 10123456789 (without leading zero)
	// Convert to string
	ltoa(mobile_num, buffer, 10);
	
	// Always display 11 digits: '0' + last 10 digits
	// Example: "10123456789" -> "0" + "10123456789" = "010123456789"
	
	uint8_t packet_len = 3 + 11;  // Always 11 digits
	DWIN_Write(0x5A);
	DWIN_Write(0xA5);
	DWIN_Write(packet_len);
	DWIN_Write(0x82);
	DWIN_Write(VP >> 8);
	DWIN_Write(VP & 0xFF);
	
	// Display '0' first
	DWIN_Write('0');
	
	// Then display the stored number (which is 10 or 11 digits)
	// If stored as 10123456789 (11 digits), skip first '1'
	// If stored as 123456789 (9 digits), this won't work properly
	for(i = 0; i < 10; i++)  // Always send 10 digits after the '0'
	{
		if(buffer[i] != '\0')
		DWIN_Write(buffer[i]);
		else
		DWIN_Write(' ');  // Padding if number is shorter
	}
}
void DWIN_CopyPaste(uint16_t VP,uint16_t PicID,uint16_t Xs,uint16_t Ys,uint16_t Xe,uint16_t Ye,uint16_t X, uint16_t Y)
{
	uint8_t b[26] = {
		0x5A,0xA5,0x17,0x82,
		(uint8_t)(VP>>8),(uint8_t)VP,
		0x00,0x06,0x00,0x01,
		(uint8_t)(PicID>>8),(uint8_t)PicID,
		(uint8_t)(Xs>>8),(uint8_t)Xs,
		(uint8_t)(Ys>>8),(uint8_t)Ys,
		(uint8_t)(Xe>>8),(uint8_t)Xe,
		(uint8_t)(Ye>>8),(uint8_t)Ye,
		(uint8_t)(X>>8),(uint8_t)X,
		(uint8_t)(Y>>8),(uint8_t)Y,
		0xFF,0x00
	};
	DWIN_SendBuffer(b,26);
}
void DWIN_Init(uint32_t baud){
	uint16_t ubrr = (F_CPU / 8 / baud) - 1;
	UCSR3A = (1 << U2X3);
	UBRR3H = (ubrr >> 8);
	UBRR3L = ubrr;
	UCSR3B = (1 << RXEN3) | (1 << TXEN3) | (1 << RXCIE3);
	UCSR3C = (1 << UCSZ31) | (1 << UCSZ30);
	//DWIN.MyType =1;
}
ISR(USART3_RX_vect){
	uint8_t data = UDR3;
	uint8_t next = (dwin_rx_head + 1) % DWIN_RX_BUFFER_SIZE;
	if (next != dwin_rx_tail) {
		dwin_rx_buffer[dwin_rx_head] = data;
		dwin_rx_head = next;
	}
}
uint8_t DWIN_BufferAvailable(void)
{
	return (uint8_t)((DWIN_RX_BUFFER_SIZE + dwin_rx_head - dwin_rx_tail) % DWIN_RX_BUFFER_SIZE);
}
uint8_t DWIN_BufferRead(void)
{
	uint8_t data = dwin_rx_buffer[dwin_rx_tail];
	dwin_rx_tail = (dwin_rx_tail + 1) % DWIN_RX_BUFFER_SIZE;
	return data;
}
uint8_t DWIN_Read(void)
{
	// Static variables keep parser state between calls
	static uint8_t state = 0;       // Current parser state
	static uint8_t len = 0;         // Payload length
	static uint8_t index = 0;       // Index in payload buffer
	static uint8_t tempbuf[40];     // Temporary payload buffer

	// If no data available, return immediately
	if (DWIN_BufferAvailable() == 0)
	return 0;

	// Read one byte from buffer
	uint8_t data = DWIN_BufferRead();

	// Parser state machine
	switch (state) {
		case 0: // Wait for header1
		if (data == 0x5A)
		state = 1;
		break;

		case 1: // Wait for header2
		if (data == 0xA5)
		state = 2;
		else
		state = 0;
		break;

		case 2: // Read length
		len = data;
		// Protect against absurd lengths
		if (len == 0 || len > sizeof(tempbuf)) {
			state = 0;
			index = 0;
			len = 0;
			break;
		}
		index = 0;
		state = 3;
		break;

		case 3: // Collect payload bytes
		tempbuf[index++] = data;

		if (index >= len) {
			// Frame complete, process it
			DWIN.FR_LEN = len;
			DWIN.Command = tempbuf[0];

			// Only accept valid commands
			if (DWIN.Command != 0x81 && DWIN.Command != 0x83) {
				state = 0;
				index = 0;
				len = 0;
				return 0;
			}

			// Safe extraction of VP and VV
			DWIN.VP = (len >= 3) ? ((uint16_t)tempbuf[1] << 8) | tempbuf[2] : 0;
			DWIN.VV = (len >= 6) ? ((uint16_t)tempbuf[4] << 8) | tempbuf[5] : 0;
			uint8_t payloadOffset = 4; // adjust per your MyType logic
			//if(DWIN.MyType==2)payloadOffset = 6;
			if (len > payloadOffset) {
				DWIN.Number = atol((char*)&tempbuf[payloadOffset]);
				DWIN._float = atof((char*)&tempbuf[payloadOffset]);
				strcpy(DWIN.String, (char*)&tempbuf[payloadOffset]);
			}
			for (uint8_t i = 0; i < sizeof(DWIN.String); i++) {
				if ((uint8_t)DWIN.String[i] == 255) {
					DWIN.String[i] = 0;
					DWIN.StringLen = i;
					break;
				}
			}
			DWIN.FrameReady = 1;

			// Reset parser for next frame
			state = 0;
			index = 0;
			len = 0;

			return 1; // Frame ready
		}
		break;
	}

	return 0; // Frame not ready yet
}
void DWIN_Debug(void)
{
	char buffer[40];

	UART_SendString(0,"VP 0x");
	sprintf(buffer, "%04X", DWIN.VP);
	UART_SendString(0,buffer);

	UART_SendString(0," VV 0x");
	sprintf(buffer, "%04X", DWIN.VV);
	UART_SendString(0,buffer);

	UART_SendString(0," Number ");
	sprintf(buffer, "%ld", DWIN.Number);
	UART_SendString(0,buffer);
	
	UART_SendString(0," RX_long ");
	//sprintf(buffer, "%.2f", DWIN._float);
	dtostrf(DWIN._float, 0, 2, buffer);  // (float, width, precision, buffer)
	UART_SendString(0,buffer);

	UART_SendString(0," String ");
	UART_SendString(0,DWIN.String);

	UART_SendString(0,"\r\n");
}

void showPlateOld(uint8_t plateIndex){
	for(uint8_t i=0;i<4;i++)  DWIN_SET(0x104+4*plateIndex+i,ArabicPlates[plateIndex][i]);
}
void showEditPlate(uint8_t n){
	for(uint8_t i=0;i<4;i++){
		if(i>=n) EditPlate[i]=0;
		DWIN_SET(0x100+i,EditPlate[i]);
	}
}
void clearPlate_Ctxt (){
	for(uint8_t i=0;i<4;i++){
		Plate_Ctxt.letter[i]=0;
		DWIN_SET(0x224+i,0);
	}
	DWIN_SET(0x228,0);
	Plate_Ctxt.number=0;
	Plate_Ctxt.letterIndex=0;
	Plate_Ctxt.numberIndex=0;
	Plate_Ctxt.part=0;
	
}
void showCL(){
	DWIN_SET(0x224+Plate_Ctxt.letterIndex,Plate_Ctxt.letter[Plate_Ctxt.letterIndex]);
}
void mangArabicKP(uint8_t k){
	printSI_Ln("mangArabicKP ",k);
	if(k<0xA){
		Plate_Ctxt.part=1;
		if(Plate_Ctxt.number<1000) {
			Plate_Ctxt.number=10*Plate_Ctxt.number+k;
			DWIN_SET(0x228,Plate_Ctxt.number);
		}
	}
	else if(k<=0x25){
		Plate_Ctxt.part=0;
		if(Plate_Ctxt.letterIndex<4){
			Plate_Ctxt.letter[Plate_Ctxt.letterIndex]=(k-9);
			showCL();
			Plate_Ctxt.letterIndex++;
		}
	}
	else {
		switch(k){
			case 0x30 : addCarToSlot(); DWIN_GO_PAGE(0); break;
			case 0x31 :
			if(Plate_Ctxt.part==0){
				if(Plate_Ctxt.letterIndex>0){
					Plate_Ctxt.letterIndex--;
					Plate_Ctxt.letter[Plate_Ctxt.letterIndex]=0;
					showCL();
				}
				
				}else{
				Plate_Ctxt.number/=10;
				DWIN_SET(0x228,Plate_Ctxt.number);
			}
			break;
			case 0x32 : DWIN_GO_PAGE(1); break;
			case 0x33 : Plate_Ctxt.part=1; break;
			case 0x34 : Plate_Ctxt.part=0; break;
		}
	}
}
uint8_t RackNumbers[4]={1,5,7,9};
uint8_t RackAddress[4]={16,48,64,80};
void setRackNumbers(int n){
	if(n<0||n>36)return ;
	if(n<4) {
		RackNumbers[0]=n;
		DWIN_SET(0x560,RackNumbers[0]);
		return ;
	}
	if(n<11) {
		RackNumbers[1]=n-4;
		DWIN_SET(0x561,RackNumbers[1]);
		return ;
	}
	if(n<24) {
		RackNumbers[2]=n-11;
		DWIN_SET(0x562,RackNumbers[2]);
		return ;
	}
	if(n<37) {
		RackNumbers[3]=n-24;
		DWIN_SET(0x563,RackNumbers[3]);
		return ;
	}
}
void sendAddStock(int n){
	if(n<0||n>32)return ;
	if(n<3) {
		//sendAddstockC(RackAddress[0]+n);
		return ;
	}
	if(n<9) {
		//sendAddstockC(RackAddress[0]+n-3);
		return ;
	}
	if(n<21) {
		//sendAddstockC(RackAddress[0]+n-9);
		return ;
	}
	if(n<33) {
		//sendAddstockC(RackAddress[0]+n-21);
		return ;
	}
}

void handelReturnTouchSpreat(){
	switch(DWIN.VV){
		case 4:SendStartSession=1;for(int i=0;i<14 ;i++) DWIN_SET(0x2+i,0); break;
		case 5:SendStartSession=2;DWIN_SET(0x10,0); break;
		case 0x53:DWIN_GO_PAGE(2); break;
		case 0x60:
		DWIN_GO_PAGE(3);
		DWIN_SET_TEXT_FIXED(0x600," ", 30);
		DWIN_SET_MOBILE_NUMBER(0x620, 0);
		break;
		case 0x65 : ShowFirstErrPage(); break;
		case 0x69 : ShowNextErrPage();	break;
		case 0x68 : ShowPrevErrPage();	break;
		case 0x67 :case 0x6A : DWIN_GO_PAGE(7);	break;
		case 0x66 : DWIN_GO_PAGE(0);	break;
		case 0x64 : DWIN_GO_PAGE(9);	break;
		case 0x91 : DWIN_GO_PAGE(11);	break;
		case 0x92 : DWIN_GO_PAGE(12);	break;
		case 0x93 : DWIN_GO_PAGE(13);load_page(0);	break;
		case 0x94 : DWIN_GO_PAGE(19);	break;
		case 0x95 : DWIN_GO_PAGE(18);	break;
		case 0x96 : DWIN_GO_PAGE(0);	break;
		case 0x97 : /*REST WIFI*/		break;
		case 0x9A : EPRM_PutUnitID();DWIN_GO_PAGE(10);	break;
		case 0x61 :case 0x98 :case 0x99 :case 0x9B :case 0x220 :
		DWIN_GO_PAGE(10);
		break;
		case 0x221 :
		if(Edit_USER_Name.pg<4){
			load_page(++Edit_USER_Name.pg);
		}
		break;
		case 0x222 :
		if(Edit_USER_Name.pg>0){
			load_page(--Edit_USER_Name.pg);
		}
		break;
	}
}
void handelReturnTouchRanges(){
	if(DWIN.VV>=0x201&&DWIN.VV<=0x219){
		//Edit user name and RFID
		Edit_USER_Name.ndx=DWIN.VV-0x201;
		loadUserRFID();
		DWIN_SET_TEXT_FIXED(0x570, Edit_USER_Name.name, 30);
		DWIN_SET_LONG(0x5b0,Edit_USER_Name.rfid);
		DWIN_GO_PAGE(20);
	}
	if(DWIN.VV>=0x100&&DWIN.VV<=0x134)mangArabicKP(DWIN.VV-0x100);
	if(DWIN.VV>=0x230&&DWIN.VV<=0x254)setRackNumbers(DWIN.VV-0x230);
	if(DWIN.VV>=0x70&&DWIN.VV<=0x90)sendAddStock(DWIN.VV-0x70);
}
void DWIN_Task(){
	DWIN.VP=0;
	if (DWIN_Read()) {
		DWIN_Debug();
		// 		handel_Multi_Input();
		// 		handel_Function_Key();
		// 		handel_Toggle_Key();
		if(DWIN.VP==1){
			handelReturnTouchSpreat();
			handelReturnTouchRanges();
		}
		if(DWIN.VP>=0x530 && DWIN.VP<=0x55F){
			int idx=DWIN.VP-0x530 ;
			int type ,unit;
			type=idx/4;
			unit=idx%4;
			uint8_t n = binaryForm( (int) DWIN.Number);
			if(unit==0) setType(type,n );
			else setAddress(type*3+unit-1,n);
			
		}
		switch(DWIN.VP){
			case 0x590:
			strncpy(Edit_USER_Name.name, DWIN.String, sizeof(Edit_USER_Name.name) - 1);
			Edit_USER_Name.name[sizeof(Edit_USER_Name.name) - 1] = '\0';  //null terminator
			DWIN_SET_TEXT_FIXED(0x570, Edit_USER_Name.name, 30);
			saveUserRFID();
			DWIN_GO_PAGE(13);
			load_page(Edit_USER_Name.ndx/5);
			break;
			case 0x640:
			// 				strcpy(Plate_Ctxt.name, DWIN.String );
			// 				DWIN_SET_TEXT_FIXED(0x600,Plate_Ctxt.name, 30);
			strncpy(Plate_Ctxt.name, DWIN.String, sizeof(Plate_Ctxt.name) - 1);
			Plate_Ctxt.name[sizeof(Plate_Ctxt.name) - 1] = '\0';  // ���� ���� null terminator
			DWIN_SET_TEXT_FIXED(0x600, Plate_Ctxt.name, 30);
			break;
			case 0x660:
			Plate_Ctxt.mob=DWIN.Number ;
			DWIN_SET_MOBILE_NUMBER(0x620, Plate_Ctxt.mob);
			DWIN_GO_PAGE(4);
			clearPlate_Ctxt();
			break;
			case 0x6C0:
			strncpy(WIFI_SET.pass, DWIN.String, sizeof(WIFI_SET.pass) - 1);
			WIFI_SET.pass[sizeof(WIFI_SET.pass) - 1] = '\0';  // ���� ���� null terminator
			DWIN_SET_TEXT_FIXED(0x680, WIFI_SET.pass, 30);
			break;
			case 0x6E0:
			strncpy(WIFI_SET.ssid, DWIN.String, sizeof(WIFI_SET.ssid) - 1);
			WIFI_SET.ssid[sizeof(WIFI_SET.ssid) - 1] = '\0';
			DWIN_SET_TEXT_FIXED(0x6A0, WIFI_SET.ssid, 30);
			break;
			
		}
		
	}
}
