enum SendState {
    STATE_WAITING,
    STATE_SENDING,
    STATE_WAIT_NET
};


class SenderFSM {
private:
    SendState state;
    uint32_t lastSendMillis;
    uint16_t currentIndex;

public:
    void loadProgress() {
        // read from EEPROM
    }

    void saveProgress() {
        // write to EEPROM
    }
  bool timeReached(){

  }
   bool eepromFull(){
    
  }
   bool netAvailable(){
    
  }
  bool sendNextBatch(){
    
  }
    void loop() {
        switch (state) {

        case STATE_WAITING:
            if (timeReached() || eepromFull()) {
                state = STATE_SENDING;
                loadProgress();
            }
            break;

        case STATE_SENDING:
            if (!netAvailable()) {
                state = STATE_WAIT_NET;
                saveProgress();
                break;
            }

            if (sendNextBatch()) {
                //currentIndex += BATCH_SIZE;
                saveProgress();
            } else {
                state = STATE_WAITING;
                
                saveProgress();
            }
            break;

        case STATE_WAIT_NET:
            if (netAvailable()) {
                state = STATE_SENDING;
                loadProgress();
            }
            break;
        }
    }
};

