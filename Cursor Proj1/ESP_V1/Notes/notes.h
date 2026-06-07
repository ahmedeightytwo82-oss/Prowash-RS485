/*
  Serial Devices
        ↓
  Frames Stream
        ↓
  ReadFrameFromStream()
        ↓
  FrameTypeHandle()
        ↓
  Store in EEPROM Queue
        ↓
  SenderFSM
        ↓
  peekBatch()
        ↓
  Send To Server
        ↓
  Update head/count
*/
//https://prowash.msol.work/login/admin
//superadmin@car.com
//tn*G!gw!U&
//car record if send twice no problem server ignore , any different store as other car
//time stamps need valid (operator_id,car_id,site_id)
//consumptions need valid (car_id,site_id,shift_mgr_id,operator_id
// all exsit
/*
[
  {
    "date": "2026-02-03T09:30:00Z",
    "car_id": "ب ت 88",
    "site_id": 3,
    "shift_mgr_id": 99,
    "operator_id": 1,
    "total_time": 45,
    "water": 120,
    "air": 30,
    "electric": 15,
    "chemical1": 5,
    "chemical2": 3,
    "chemical3": 0,
    "chemical4": 2,
    "chemical5": 0,
    "polish1": 1,
    "polish2": 0,
    "polish3": 0,
    "polish4": 0,
    "ppf_body": "test",
    "ppf_glass": "test11"
  }
]

*/



notes 1
// Simple active cars list manager.
// Stores up to 5 cars using a unique key (shiftID + carID)
// and the car plate text.
//
// Functions:
// - addActiveCar()    : add a new active car.
// - removeActiveCar() : remove a car from the active list.
// - getCarID()        : get plate string using shiftID and carID.
// - clearActiveCars() : clear all stored cars.
//
// Empty slots are marked with key = 99.


notes 2
// Upload EEPROM records in small JSON batches using a state machine.
void processUpload() ;
// STATE_FILL : Fill JSON buffer from EEPROM records.
// STATE_SEND : Send current JSON batch to server.
// STATE_WAIT : Wait before continuing next upload batch.
// STATE_IDLE : Upload finished or stopped.

notes 3
// Unified state-machine to stream multiple EEPROM tables as JSON 
//using table-specific converters.
🧠 Design summary 
One unified upload system for all EEPROM tables.
Each table is linked with its own converter function.
Data is read from EEPROM one record at a time.
Each record is converted to JSON using function pointers.
All tables share the same state machine (no duplicated code).
Easy to add new table: just add {table, convertFunc} entry.
JSON is built manually using char[] (no String class).
Designed to reduce RAM usage and avoid fragmentation.
Upload process is streamed in batches to fit buffer limits.
