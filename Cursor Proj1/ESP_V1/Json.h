#include <Arduino.h>

#define MIN_BYTES_TO_SEND 30
#define MAX_JSON_SIZE 3500
#define Safe_JSON_SIZE 2500 //350
#define BATCH_CAR 6
#define BATCH_TIME_STAMPS 5
#define BATCH_CONSUMPTION 5
#define BATCH_SHIFT 5
#define TABLES_COUNT 4
#define DEBUG_OFFLINE_UPLOAD

const char arabicLetters[] = "ا ب ت ث ج ح خ د ذ ر ز س ش ص ض ط ظ ع غ ف ق ك ل م ن ه و ي ";
class Utility {
 public:
  char* addNumber(uint32_t num, char* buf) {
      if (num == 0) {
          *buf++ = '0';
          return buf;
      }

      uint32_t n = num;
      uint8_t digits = 0;
      uint32_t t = n;

      while (t > 0) {
          t /= 10;
          digits++;
      }

      for (int i = digits - 1; i >= 0; i--) {
          uint32_t div = 1;
          for (int j = 0; j < i; j++) div *= 10;
          *buf++ = '0' + (n / div) % 10;
      }

      return buf;
   }
  char* addText(const char* txt, char* buf){
      while (*txt) {
          *buf++ = *txt++;
      }
      return buf;
   }

  char* epochToDate(uint32_t epochSec,char* buf){
      static const uint8_t daysInMonth[]={31,28,31,30,31,30,31,31,30,31,30,31};

      uint32_t sec=epochSec;

      uint16_t days=sec / 86400;
      sec%=86400;

      uint8_t hours=sec / 3600;
      sec%=3600;

      uint8_t minutes=sec / 60;
      uint8_t seconds=sec % 60;

      uint16_t year=2026;
      uint8_t month=1;

      while(days >= daysInMonth[month-1]){
          days-=daysInMonth[month-1];
          month++;

          if(month > 12){
              month=1;
              year++;
          }
      }

      uint8_t day=days + 1;

      buf=addNumber(year,buf);
      *buf++='-';

      if(month < 10) *buf++='0';
      buf=addNumber(month,buf);
      *buf++='-';

      if(day < 10) *buf++='0';
      buf=addNumber(day,buf);
      *buf++=' ';

      if(hours < 10) *buf++='0';
      buf=addNumber(hours,buf);
      *buf++=':';

      if(minutes < 10) *buf++='0';
      buf=addNumber(minutes,buf);
      *buf++=':';

      if(seconds < 10) *buf++='0';
      buf=addNumber(seconds,buf);

      return buf;
    }
  
  char* plateToString(uint8_t plateArray[], uint16_t plateNumber, char* buf) {
    for (int i = 0; i < 4; i++) {
      uint8_t code = plateArray[i];
      if (code == 0) break;

      int start = (code - 1) * 3;

      *buf++ = arabicLetters[start];
      *buf++ = arabicLetters[start + 1];
      *buf++ = arabicLetters[start + 2];
    }
    buf = addNumber(plateNumber, buf);
    return buf;
   }    
  char* mobileToString(uint32_t mobile, char* buf) {
    // "0" + mobile
    *buf++ = '0';
    buf = addNumber(mobile, buf);
    return buf;
   }

 } myUtility;
///////////////////////////////////////////////////////
typedef char*  (*ConvertFunc)(void* record, char* buf);
struct TableLink {
    EepromTable* table;
    ConvertFunc  convert;
 };
static char jsonBuffer[MAX_JSON_SIZE]="Ahmed Hamada ggg";
WiFiClientSecure client;
HTTPClient http;
// Temporary demo cars for testing without master data.
CarPayload_t demoCars[BATCH_CAR] = {
  { {{1,2,3,0}, 117},   "Lolo Aldeeb",     1015614049 },
  { {{4,5,6,0}, 227},   "Ahmed Hamada",    1015614049 },
  { {{7,8,0,0}, 337},   "Ali Baker",       1015614049 },
  { {{9,10,3,0}, 447},  "Mahmuode Gamal",  1015614049 },
  { {{11,12,13,0}, 557},"Ahmed Fawzy",     1015614049 },
  { {{5,3,2,0}, 34},    "dd vv",           10177788849 }
 };
// Temporary demo consumptions for testing queue/storage/upload.
CarConsumptionPayload_t demoConsumptions[BATCH_CONSUMPTION] = {
  // dateOffset, carID, managerID, shiftID, totalTime, waterUsed, airUsed, electricalUsed,
  // chemicalUsed[5], poleshUsed[4], ppf_body, ppf_glass

  {0,  {{1,2,3,0}, 1},   1, 25, 120, 15,  8,  {10,5,0,0,0},  {2,1,0,0}, 0, 0},
  {15, {{4,5,6,0}, 2},   1, 32, 180, 20, 12,  {15,8,2,0,0},  {1,1,0,0}, 0, 0},
  {30, {{7,8,0,0}, 3},   1, 18, 90,  10,  6,  {5,2,1,0,0},   {0,0,0,0}, 0, 0},
  {45, {{9,10,3,0}, 4},  1, 40, 250, 28, 15,  {20,10,5,1,0}, {3,1,1,0}, 0, 0},
  {60, {{11,12,13,0},5}, 1, 22, 140, 16,  9,  {12,4,0,0,0},  {1,0,0,0}, 0, 0}
 };
// Temporary demo time Stamps for testing queue/storage/upload.
timeStampsPayload_t demoTimeStamps[6] = {
  // sessionID, unitID, carID{letter[4], number}, operatorID, startTime, sessionTime, data[8]
  {1, 1, {{1,2,3,0}, 117}, 1, 0,       300,  {10,20,30,40,0,0,0,0}},
  {2, 1, {{4,5,6,0}, 227}, 2, 3600,    3600, {11,21,31,41,0,0,0,0}},
  {3, 2, {{7,8,0,0}, 337}, 1, 86400,   1800, {12,22,32,42,0,0,0,0}},
  {4, 2, {{9,10,3,0}, 447}, 1, 172800,  3600, {13,23,33,43,0,0,0,0}},
  {5, 3, {{11,12,13,0}, 557}, 2, 259200, 900, {14,24,34,44,0,0,0,0}},
  {6, 3, {{11,12,13,0}, 557}, 2, 345600, 900, {15,25,35,45,0,0,0,0}}
 };
char* convertCarRecord(void* rec, char* buf) {
    CarPayload_t* r = (CarPayload_t*)rec;

    buf = myUtility.addText("{ \"id\": \"", buf);
    // Convert the sub-struct carID (letters and numbers) to a unified plate string for "id"
    buf = myUtility.plateToString(r->carID.letter, r->carID.number, buf);
    buf = myUtility.addText("\"", buf);

    buf = myUtility.addText(", \"owner\": \"", buf);
    buf = myUtility.addText(r->ownerName, buf);
    buf = myUtility.addText("\"", buf);

    buf = myUtility.addText(", \"mob\": \"", buf);
    buf = myUtility.mobileToString(r->mobile, buf);
    buf = myUtility.addText("\"", buf);

    buf = myUtility.addText(", \"site_id\": ", buf);
    buf = myUtility.addNumber(SITE_ID, buf);

    buf = myUtility.addText(" }", buf);

    return buf;
 }
char* convertCarConsumption(void* rec, char* buf){
    CarConsumptionPayload_t* r = (CarConsumptionPayload_t*)rec;
    char* start = buf;  

    buf = myUtility.addText("{", buf);

    // date (ISO string)
    buf = myUtility.addText("\"date\":\"", buf);
    buf = myUtility.epochToDate(r->dateOffset, buf);
    buf = myUtility.addText("\",", buf);

    // car_id (plate)
    buf = myUtility.addText("\"car_id\":\"", buf);
    buf = myUtility.plateToString(r->carID.letter, r->carID.number, buf);
    buf = myUtility.addText("\",", buf);

    // site_id (needs external value or constant)
    buf = myUtility.addText("\"site_id\":", buf);
    buf = myUtility.addNumber(SITE_ID, buf);
    buf = myUtility.addText(",", buf);

    // shift manager
    buf = myUtility.addText("\"shift_mgr_id\":", buf);
    buf = myUtility.addNumber(r->managerID, buf);
    buf = myUtility.addText(",", buf);

    // operator (not in old struct → assume managerID)
    buf = myUtility.addText("\"operator_id\":", buf);
    buf = myUtility.addNumber(r->managerID, buf);
    buf = myUtility.addText(",", buf);

    // total time
    buf = myUtility.addText("\"total_time\":", buf);
    buf = myUtility.addNumber(r->totalTime, buf);
    buf = myUtility.addText(",", buf);

    // water / air / electric
    buf = myUtility.addText("\"water\":", buf);
    buf = myUtility.addNumber(r->waterUsed, buf);
    buf = myUtility.addText(",", buf);

    buf = myUtility.addText("\"air\":", buf);
    buf = myUtility.addNumber(r->airUsed, buf);
    buf = myUtility.addText(",", buf);

    buf = myUtility.addText("\"electric\":", buf);
    buf = myUtility.addNumber(r->electricalUsed, buf);
    buf = myUtility.addText(",", buf);

    // chemical1..5
    for(uint8_t i=0;i<5;i++){
        buf = myUtility.addText("\"chemical", buf);
        buf = myUtility.addNumber(i+1, buf);
        buf = myUtility.addText("\":", buf);
        buf = myUtility.addNumber(r->chemicalUsed[i], buf);
        if(i<4) buf = myUtility.addText(",", buf);
    }
    buf = myUtility.addText(",", buf);

    // polish1..4
    for(uint8_t i=0;i<4;i++){
        buf = myUtility.addText("\"polish", buf);
        buf = myUtility.addNumber(i+1, buf);
        buf = myUtility.addText("\":", buf);
        buf = myUtility.addNumber(r->poleshUsed[i], buf);
        if(i<3) buf = myUtility.addText(",", buf);
    }
    buf = myUtility.addText(",\"ppf_body\":\"\"", buf);
    buf = myUtility.addText(",\"ppf_glass\":\"\"", buf);

    buf = myUtility.addText("}", buf);

    return buf;
 }
char* convertTimeStapms(void* rec,char* buf){
    timeStampsPayload_t* r=(timeStampsPayload_t*)rec;

    buf=myUtility.addText("{ \"unit_id\": ",buf);
    buf=myUtility.addNumber(r->uintID,buf);

    buf=myUtility.addText(", \"session_start_time\": \"",buf);
    buf=myUtility.epochToDate(1000 + r->startTime,buf);
    buf=myUtility.addText("\"",buf);

    buf=myUtility.addText(", \"session_end_time\": \"",buf);
    buf=myUtility.epochToDate(1000 + r->startTime + r->sessionTime,buf);
    buf=myUtility.addText("\"",buf);

    buf=myUtility.addText(", \"operator_id\": ",buf);
    buf=myUtility.addNumber(r->operatorID,buf);

    buf=myUtility.addText(", \"car_id\": \"",buf);
    buf=myUtility.plateToString(r->carID.letter,r->carID.number,buf);
    buf=myUtility.addText("\"",buf);

    buf=myUtility.addText(", \"site_id\": ",buf);
    buf=myUtility.addNumber(SITE_ID,buf);

    buf=myUtility.addText(" }",buf);

    return buf;
 }
char* convertEvent(void* rec, char* buf){
    EventPayload_t* r = (EventPayload_t*)rec;
    char* start = buf;

    buf = myUtility.addText("{", buf);

    buf = myUtility.addText("\"id\":", buf);
    buf = myUtility.addNumber(r->id, buf);

    buf = myUtility.addText(",\"date\":\"", buf);
    buf = myUtility.epochToDate(r->date, buf);

    buf = myUtility.addText("\",\"time\":\"", buf);
    //buf = myUtility.timeToString(r->time, buf); // لازم function أو encode method

    buf = myUtility.addText("\",\"site_id\":", buf);
    buf = myUtility.addNumber(SITE_ID, buf);

    buf = myUtility.addText(",\"u_id\":", buf);
    buf = myUtility.addNumber(r->u_id, buf);

    buf = myUtility.addText("}", buf);

    return buf;
 }
TableLink EprmTables[MAX_Payload_Num] = {
    { &EventTable, convertEvent },  
    { &carRegisterTable,convertCarRecord }, 
    { &carConsumptionTable, convertCarConsumption } ,     
    { &timeStampsTable , convertTimeStapms }   
 };

void jsonInit(){  
  const char* url = "https://prowash.msol.work/api";
  client.setInsecure(); // test only
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");
 }
void jsonInit(const char* endpoint) {
    char fullURL[128];
    strcpy(fullURL, "https://prowash.msol.work/api"); // السيرفر الثابت
    strcat(fullURL, endpoint);                         // الإيندبوينت المتغير

    client.setInsecure(); // test only
    http.begin(client, fullURL);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Accept", "application/json");
    Serial.print("fullURL ");
    Serial.println(fullURL);
 }
enum UploadState {
    STATE_IDLE,
    STATE_FILL,
    STATE_SEND,
    STATE_WAIT,
    STATE_DONE
 };
UploadState uploadState = STATE_IDLE;

char* jsonPos = jsonBuffer;
uint8_t tableRecord[70];
uint8_t TableIndex = 0, TableDone = 0;
TableLink* currentTable;
int httpResponseCode;
uint32_t uploadTimer;

void startUpload(uint8_t tblIndex) {
    TableIndex = tblIndex;
    // CRITICAL FIX 1: Enforce physical wipe of the global JSON buffer to clear any old garbage data
    memset(jsonBuffer, 0, MAX_JSON_SIZE); 
    switch(tblIndex) {
        case 0: jsonInit("/webhooks/event/store"); break;
        case 1: jsonInit("/webhooks/cars/store"); break;     
        case 2: jsonInit("/webhooks/consumptions/store"); break;   
        case 3: jsonInit("/webhooks/time/stamps/store"); break;
        
        default: return;
    }

    Serial.println(F("=== START UPLOAD ==="));
    Serial.print(F("TableIndex=")); Serial.println(TableIndex);

    // Initialize shadow pointers safely
    EprmTables[TableIndex].table->beginUpload(); 
    EprmTables[TableIndex].table->printMeta();

    // Prepare fresh JSON buffer header
    jsonPos = jsonBuffer;
    jsonPos = myUtility.addText("[\n", jsonPos);

    TableDone = 0;
    uploadState = STATE_FILL;
}


void processUpload() {
    static uint32_t uploadTimer = 0;
    static bool firstRecord = true, jsonClosed = 0;

    switch(uploadState) {

        case STATE_IDLE:
            if ((millis() - uploadTimer) < 30000) return; // Wait upload interval

            Serial.println(F("=== UPLOAD START ==="));
            uploadTimer = millis();
            
            // FIXED: Fully reset local state indicators before driving into startUpload
            firstRecord = true;
            jsonClosed = 0;
            
            startUpload(0); // Start cascading sequence from table 0 sequentially
        break;

       case STATE_FILL:
            // Check if buffer is reaching safety size limit
            if ((uint16_t)(jsonPos - jsonBuffer) > (MAX_JSON_SIZE - Safe_JSON_SIZE)) {
                Serial.println(F("JSON BUFFER FULL - Splitting Batch"));
                TableDone = 0; 
                uploadState = STATE_SEND;
                break;
            }

            // Consume record via shadow pointers safely
            if (EprmTables[TableIndex].table->peek(tableRecord)) {
                if (!firstRecord) {
                    jsonPos = myUtility.addText(",\n", jsonPos);
                }
                firstRecord = false;
                
                // Convert binary EEPROM record to JSON
                jsonPos = EprmTables[TableIndex].convert(tableRecord, jsonPos);
                Serial.print(F("Add record from table ")); Serial.println(TableIndex);
            }
            else {
                Serial.print(F("Table finished or empty: ")); Serial.println(TableIndex);
                TableDone = 1; // Mark current table as completed/checked
                uploadState = STATE_SEND;
            }
        break;

        case STATE_SEND:
            if (firstRecord) {
                Serial.println(F("No records found in this table, skipping..."));
                
                TableIndex++; // Move to next table index
                if (TableIndex >= TABLES_COUNT) {
                    Serial.println(F("ALL TABLES CHECKED - GOING IDLE"));
                    uploadState = STATE_IDLE; 
                } else {
                    Serial.print(F("SWITCHING TO NEXT TABLE DIRECTLY: ")); Serial.println(TableIndex);
                    
                    // FIXED: Reset flags for the next table before starting it
                    firstRecord = true;
                    jsonClosed = 0;
                    startUpload(TableIndex); 
                }
                break;
            }

            // Properly close JSON array bracket
            if (!jsonClosed) {
                jsonPos = myUtility.addText("\n]\0", jsonPos);
                jsonClosed = 1;
            }
            
            Serial.println(F("POST JSON:"));
            Serial.println(jsonBuffer);

            httpResponseCode = http.POST(jsonBuffer);
            Serial.print(F("HTTP Code Response = ")); Serial.println(httpResponseCode);

            uploadTimer = millis();
            uploadState = STATE_WAIT;
        break;

        case STATE_WAIT:
            if ((millis() - uploadTimer) < 2000) return; // Wait response settle
            
            bool uploadSuccess = false;
            if (httpResponseCode == 200 || httpResponseCode == 201 || httpResponseCode == 422) {
                uploadSuccess = true;
            }
            #ifdef DEBUG_OFFLINE_UPLOAD
              if (httpResponseCode == -1) {
                  Serial.println(F("Offline debug success simulated"));
                  uploadSuccess = true;
              }
            #endif

            if (uploadSuccess) {
                Serial.println(F("UPLOAD SUCCESS"));

                // Commit the shadow pointers safely to physical metadata
                EprmTables[TableIndex].table->updateMeta();
                EprmTables[TableIndex].table->printMeta();

                if (TableDone) {
                    TableIndex++;
                    if (TableIndex >= TABLES_COUNT) {
                        Serial.println(F("ALL TABLES COMPLETED"));
                        uploadState = STATE_IDLE;
                        break;
                    }

                    Serial.print(F("SWITCHING TO NEXT TABLE: ")); Serial.println(TableIndex);
                    
                    // CRITICAL FIX: Reset flags to avoid carrying old JSON closed state to the next table
                    firstRecord = true;
                    jsonClosed = 0;
                    
                    startUpload(TableIndex);
                }
                 else {
                    // Current table has more data, preparing next chunk safely
                    Serial.println(F("Preparing next batch chunk for same table..."));
                    
                    // CRITICAL FIX 2: Clear buffer completely before starting the second chunk of the same table
                    memset(jsonBuffer, 0, MAX_JSON_SIZE); 
                    
                    jsonPos = jsonBuffer;
                    jsonPos = myUtility.addText("[\n", jsonPos);
                    
                    jsonClosed = 0;
                    firstRecord = true;
                    
                    uploadState = STATE_FILL; // Safely re-enter fill loop with clean memory
                }
            }
            else {
                Serial.println(F("UPLOAD FAILED - Will Retry Current Buffer"));
                // Secure rollback: Do NOT touch EEPROM shadow pointers, retry sending identical JSON buffer
                uploadState = STATE_SEND; 
            }
        break;
    }
}


