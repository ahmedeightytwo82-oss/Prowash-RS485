void initHW() { 
    Serial.begin(115200);
    Serial2.begin(9600);
    WiFi.begin(ssid, password);
    int cnt=0;
    while (WiFi.status() != WL_CONNECTED&&cnt<10) {
        delay(500);
        Serial.print(".");
        cnt++;
    }
    if(cnt>=10)Serial.println("\nWiFi Failed");
    else Serial.println("\nWiFi connected");
  
    Wire.begin();
    eprom.begin();
   
    
    carRegisterTable.begin(
        CAR_TABLE_START_ADD,
        sizeof(CarPayload_t),
        CAR_COUNT
        );

    timeStampsTable.begin(
        STAMP_TABLE_START_ADD,
        sizeof(timeStampsPayload_t),
        TIMESTAMP_COUNT
        );

    carConsumptionTable.begin(
        CONS_TABLE_START_ADD,
        sizeof(CarConsumptionPayload_t),
        CAR_COUNT
        );

    EventTable.begin(
        EVENT_TABLE_START_ADD,
        sizeof(EventPayload_t),
        EVENT_RECORDS
        );
 
    }
bool shouldSend(struct tm &timeinfo){
    // 1. Check size condition first (priority)
    for (uint8_t i = 0; i < MAX_Payload_Num; i++) {
        uint8_t usage = EprmTables[i].table->getUsage(); // internal function
        if (usage >= 80) {
            return true; // immediate send
        }
    }
    // 2. If no table exceeded threshold → check time
    if (timeinfo.tm_hour == 3 && timeinfo.tm_min == 0) {
        return true;
    }

    return false;
 }
void FrameTypeHandle(uint8_t type, uint8_t* payload, uint8_t payloadLength) {
    static uint16_t latestSessionID = 0;
    
    switch(type) {
        
        // --- 1. TIMESTAMP TABLE (Timeline Window) ---
        case FRAME_END_SESSION: { // Added curly bracket to isolate scope
            Serial.println(F("FRAME_END_SESSION"));
            if(payloadLength != sizeof(timeStampsPayload_t)) {
                Serial.println(F("Invalid payload size for Session"));
                return;
            }

            timeStampsPayload_t* session = (timeStampsPayload_t*)payload;
            uint16_t sessionID = session->sessionID;
            
            if(latestSessionID == 0) {
                latestSessionID = sessionID;                
            } else {
                // Reject sessions that are too old compared to our current window tracking
                if((int16_t)(latestSessionID - sessionID) > 36) {
                    Serial.println(F("Reject old sessions"));
                    return;
                }
                // Reject invalid forward steps that break safety limits
                if((int16_t)(sessionID - latestSessionID) > 36) {
                    Serial.println(F("Reject invalid future jump"));
                    return;
                }
            }

            if(sessionID > latestSessionID) latestSessionID = sessionID;

            // Save using our pushID method designed for timeline handling
            timeStampsTable.pushID(sessionID, payload);
            break;
        } // Closed scope

        // --- 2. CAR REGISTER TABLE (Normal Append Queue) ---
        case FRAME_CarRecord: { // Added curly bracket to isolate scope
            Serial.println(F("FRAME_CAR_RECORD"));            
            if(payloadLength != sizeof(CarPayload_t)) {
                Serial.println(F("Invalid payload size for Car Record"));
                return;
            }
          
            
            // Save using the standard sequential append method
            if (carRegisterTable.push(payload)) {
                Serial.println(F("carRegisterTable successfully saved."));
            } else {
                Serial.println(F("carRegisterTable failed to save (Buffer full or write error)."));
            }
            break;
        } // Closed scope

        // --- 3. CONSUMPTION TABLE (Normal Append Queue) ---
        case FRAME_Consumption: { // Added curly bracket to isolate scope
            Serial.println(F("FRAME_CONSUMPTION"));
            
            // NOTE: If 'CarConsumptionPayload_t' shows error, ensure its Struct header file is included
            #ifdef CarConsumptionPayload_t
            if(payloadLength != sizeof(CarConsumptionPayload_t)) {
                Serial.println(F("Invalid payload size for Consumption"));
                return;
            }
            #endif
            
            // Fixed table name to 'carConsumptionTable' based on compiler suggestion
            if (carConsumptionTable.push(payload)) {
                Serial.println(F("carConsumptionTable successfully saved."));
            } else {
                Serial.println(F("carConsumptionTable failed to save (Buffer full or write error)."));
            }
            break;
        } // Closed scope
        case FRAME_Event: {
            Serial.println(F("FRAME_EVENT"));

            if(payloadLength != sizeof(EventPayload_t)) {
                Serial.println(F("Invalid payload size for MasterEvent"));
                return;
            }

            if (EventTable.push(payload)) {
                Serial.println(F("EventTable saved."));
            } else {
                Serial.println(F("EventTable failed (full/error)."));
            }
            break;
        }
        // --- DEFAULT CASE FOR UNKNOWN TRAFFIC ---
        default:
            Serial.print(F("Unknown frame type received: "));
            Serial.println(type);
            break;
    }
}


