
#include "GPIO.h"
#include "UART.h"
#include "RTC.h"
#include "DWIN.h"

#include "RS485.h"
#include "wiegand.h"
#include "DB.h"

int main(void){

 	UART_Init(0, 9600);//Debug on PC Serial
 	UART_Init(1, 9600); // RS485
	UART_Init(2, 9600); // ESP @ UART2
 	DWIN_Init(9600);  //DWIN @ UART3
	
	Config_OutPins();
	_delay_ms(1000);
	DWIN_GO_PAGE(0);	
	printIntLn(670);
	timer0_init();
	//makeOpScrExample();
	clearConsumptions();
	Plate_Ctxt.letter[0]=11;	Plate_Ctxt.number=23;addCarToSlot();
 	Plate_Ctxt.letter[0]=12;	Plate_Ctxt.number=24;addCarToSlot();
	Plate_Ctxt.letter[0]=13;	Plate_Ctxt.number=25;addCarToSlot();
	EPRM_GetUnitID();
	fillUnits();
	fillOperators();
	updateOpratorScreen();

// 	cancelOprSelection(0);
// 	cancelOprSelection(1);
// 	cancelOprSelection(2);	
// 	selectedSlot=0;
// 	exitCar(selectedSlot);

	
	//ShowErrorsPage(1);
	//rowTypeUnit[0]=0xAA88;
	//
	
	writeRowTypeUnitToDWIN();
	printIntLn(2224);
	WIEGAND_Init();
	//init_eeprom_users();
	loadRFIDs();
	//load_page(Edit_USER_Name.pg=0);
	//setting key pin
	DDRF &= ~(1 << PF1);   // Set as INPUT
	PORTF |= (1 << PF1);   // Enable internal pull-up	
	//TestSendToESP();
    while (1){				
		FramTX_RX_Task();
		DWIN_Task();
		handelMaster();
		
    }
}

