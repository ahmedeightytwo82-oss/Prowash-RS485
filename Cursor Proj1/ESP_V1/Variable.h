#define SITE_ID 1
/* ================== WIFI CONFIG ================== */
const char* ssid     = "wrong to test";
//const char* ssid     = "Hamada";
const char* password = "Hamada01015614049@2025";

/////////////////////////////////////////////////
I2C_eeprom eprom(0x50, I2C_DEVICESIZE_24LC256);

#define SETTINGS_SIZE     100
#define META_SIZE         20
#define GAP_SIZE          50

#define EEPROM_SIZE       (256000/8) //(512000/8)
#define EVENT_RECORDS     100
#define EVENT_SIZE        sizeof(EventPayload_t)

#define EVENT_TABLE_SIZE  (META_SIZE + GAP_SIZE + (EVENT_RECORDS * EVENT_SIZE))
#define FIXED_SPACE       (SETTINGS_SIZE + EVENT_TABLE_SIZE)

#define STAMPS_PER_CAR  13

#define CAR_BLOCK_SIZE \
    (sizeof(CarPayload_t) + \
     sizeof(CarConsumptionPayload_t) + \
     (STAMPS_PER_CAR * sizeof(timeStampsPayload_t)))
#define AVAILABLE_SPACE     (EEPROM_SIZE - FIXED_SPACE)
#define CAR_COUNT           (AVAILABLE_SPACE / CAR_BLOCK_SIZE)
#define TIMESTAMP_COUNT     (CAR_COUNT * STAMPS_PER_CAR)

#define SETTINGS_START_ADD      0

#define EVENT_TABLE_START_ADD   (SETTINGS_START_ADD + SETTINGS_SIZE)

#define CAR_TABLE_START_ADD     (EVENT_TABLE_START_ADD + EVENT_TABLE_SIZE)

#define CONS_TABLE_START_ADD    (CAR_TABLE_START_ADD + \
                                (sizeof(CarPayload_t) * CAR_COUNT) + \
                                META_SIZE + GAP_SIZE)

#define STAMP_TABLE_START_ADD   (CONS_TABLE_START_ADD + \
                                (sizeof(CarConsumptionPayload_t) * CAR_COUNT) + \
                                META_SIZE + GAP_SIZE)

/*EEPROM
  │
  ├── SETTINGS (100B)
  │
  ├── EVENTS (100 records)
  │
  └── CAR BLOCKS × CAR_COUNT
      ├── CarPayload
      ├── CarConsumption
      └── 13 × TimeStamps
 */





EepromTable carRegisterTable(eprom),
            carConsumptionTable(eprom),
            timeStampsTable(eprom),            
            EventTable(eprom);


