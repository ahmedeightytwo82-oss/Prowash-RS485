/*
 * Config.c
 *
 * Created: 31/12/2025 7:39:27 AM
 *  Author: HP
 */ 
#include "Config.h"
uint8_t unitAdd[40] = {
	16, 17, 0,    // Type 1
	32, 33, 0,    // Type 2
};
uint8_t unitAdd2[40] = {
	16, 17, 0,    // Type 1
	32, 33, 0,    // Type 2
	48, 49, 0,    // Type 3
	64, 65, 0,    // Type 4
	80, 81, 0,    // Type 5
	96, 97, 0,    // Type 6
	112, 113, 0,  // Type 7
	128, 129, 0,  // Type 8
	144, 145, 0,  // Type 9
	160, 161, 0,  // Type 10
	176, 177, 0,  // Type 11
	192, 193, 0,  // Type 12
	208, 209, 0   // Type 13
};

uint8_t startFlages[5],endFlages[5];	
Frame_MasterToSlave rx_frame;
volatile uint8_t tx_buffer[20] ;
volatile uint8_t rx_buffer[40];
volatile uint8_t rx_frameHead=0;

uint8_t length_to_send =12,FRAME_SIZE_MAX=sizeof(Frame_MasterToSlave) ;
uint8_t slave_addr=1,SendStartSession;
uint8_t EditPlate[5]={1,2,4,5,6};
uint8_t ArabicPlates[5][5]={{1,2,3,4,5},{6,7,8,9,10},{13,14,15,16,17},{18,19,20,21,22},{23,24,25,26,27}};
uint8_t arabicIndex =4,pltIndex;




uint8_t dec2bcd(uint8_t v) { return ((v/10)<<4) | (v%10); }
uint8_t bcd2dec(uint8_t v) { return ((v>>4)*10) + (v&0x0F); }

uint32_t DateToSeconds(const DateTime *dt){// Convert DateTime struct to seconds since 1-1-2025
	uint32_t days = 0;

	// Add years
	days += (uint32_t)dt->year * 400;

	// Add months
	days += (uint32_t)(dt->month - 1) * 31;

	// Add days
	days += (uint32_t)(dt->day - 1);

	// Convert to seconds
	uint32_t total_seconds = days * 86400;

	// Add time of day
	total_seconds += 3600L*dt->hour ;
	total_seconds += 60L* dt->min ;
	total_seconds += dt->sec;

	return total_seconds;
}
DateTime SecondsToDate(uint32_t t){ // Convert seconds since 1-1-2025 to date/time
	DateTime dt;
	uint32_t days_total = t / 86400;       // total days since 1-1-2025
	uint32_t sec_remaining = t % 86400;    // remaining seconds within the day

	// Calculate year
	dt.year = days_total / 400;            // each year = 400 days
	days_total %= 400;                      // remove full years

	// Calculate month
	dt.month = days_total / 31 + 1;        // each month = 31 days
	days_total %= 31;                       // remove full months

	// Calculate day
	dt.day = days_total + 1;               // day within month (1..31)

	// Calculate hour, minute, second
	dt.hour = sec_remaining / 3600;
	dt.min = (sec_remaining % 3600) / 60;
	dt.sec = sec_remaining % 60;

	return dt;
}
void DateToString(const DateTime *dt, char *buf){
	// Convert DateTime to string "YYYY-MM-DD HH:MM:SS"
	// --- Year ---
	uint16_t year = dt->year + 2025;
	buf[0] = '0' + (year / 1000);
	buf[1] = '0' + ((year/ 100) % 10);
	buf[2] = '0' + ((year/ 10) % 10);
	buf[3] = '0' + (year% 10);

	buf[4] = '-';

	// --- Month ---
	buf[5] = '0' + (dt->month / 10);
	buf[6] = '0' + (dt->month % 10);

	buf[7] = '-';

	// --- Day ---
	buf[8]  = '0' + (dt->day / 10);
	buf[9]  = '0' + (dt->day % 10);

	buf[10] = ' ';

	// --- Hour ---
	buf[11] = '0' + (dt->hour / 10);
	buf[12] = '0' + (dt->hour % 10);

	buf[13] = ':';

	// --- Minute ---
	buf[14] = '0' + (dt->min / 10);
	buf[15] = '0' + (dt->min % 10);

	buf[16] = ':';

	// --- Second ---
	buf[17] = '0' + (dt->sec / 10);
	buf[18] = '0' + (dt->sec % 10);

	// Null termination
	buf[19] = '\0';
}
uint8_t calcCRC(){
	return 0;
}
uint8_t calcCRC_rx(){
	return 0;
}
uint32_t calcDate(){
	//return(g_millis);
	return 0 ;
}

uint32_t g_millis=0;
uint32_t millis(void)
{
	return g_millis;
}
uint8_t getStartFlages(uint8_t flag){
	uint8_t byte = flag >> 3;
	uint8_t bit  = 1 << (flag & 0x07);
	return (startFlages[byte]  &bit);
}
uint8_t getEndFlages(uint8_t flag){
	uint8_t byte = flag >> 3;
	uint8_t bit  = 1 << (flag & 0x07);
	return (endFlages[byte]  &bit);
}
void setStartFlages(uint8_t flag){
	uint8_t byte = flag >> 3;
	uint8_t bit  = 1 << (flag & 0x07);
	startFlages[byte] |= bit;   // Set start
	endFlages[byte]   &= ~bit;  // Clear matching end
}
void setEndFlages(uint8_t flag){
	uint8_t byte = flag >> 3;
	uint8_t bit  = 1 << (flag & 0x07);
	endFlages[byte]   |= bit;   // Set end
	startFlages[byte] &= ~bit;  // Clear matching start
}
void clearStartFlages(uint8_t flag){
	uint8_t byte = flag >> 3;
	uint8_t bit  = 1 << (flag & 0x07);

	startFlages[byte] &= ~bit;   // Clear start only
}
void clearEndFlages(uint8_t flag){
	uint8_t byte = flag >> 3;
	uint8_t bit  = 1 << (flag & 0x07);

	endFlages[byte] &= ~bit;     // Clear end only
}
uint8_t binaryForm( int n){
	uint8_t bN =0;
	if(n/1000%10)bN+=8;
	if(n/100%10)bN+=4;
	if(n/10%10)bN+=2;
	if(n%10)bN+=1;
	return bN ;
}