#pragma once
#include "I2C_eeprom.h"

#define META_MAGIC 0xA55A
#define META_SIZE  10
typedef struct {
    uint16_t recordSize;
    uint16_t maxRecords;
    uint16_t overhead;   // meta size + safety gap
} TableLayout_t;
typedef struct {
    uint16_t startAddr;
    TableLayout_t cfg;
} TableRegion_t;
uint16_t buildEEPROMLayout(TableRegion_t* tables, uint8_t count, uint16_t baseAddr){

    uint16_t addr = baseAddr;

    for(int i = 0; i < count; i++){

        // align 2 bytes (optional safety)
        if(addr % 2) addr++;

        tables[i].startAddr = addr;

        uint32_t tableSize =
            (uint32_t)tables[i].cfg.recordSize * tables[i].cfg.maxRecords
            + tables[i].cfg.overhead;

        addr += tableSize;
    }

    return addr; // end of EEPROM used space
}

struct TableMeta {
    uint16_t magic;
    uint16_t head;   // Write Pointer: Points to the NEXT empty slot for appending
    uint16_t tail;   // Read Pointer: Points to the OLDEST unsent record
    int16_t count;   // Active unsent record count
    uint16_t baseID; // For relative offsets in Timestamp table
    uint8_t  flags;
    uint8_t  crc;
};

class EepromTable {
private:
    I2C_eeprom& eeprom;
    uint16_t base;
    uint16_t recordSize;
    uint16_t maxRecords;
    uint8_t batchSize;
    TableMeta meta;

    // Shadow pointers for secure upload state
    uint16_t shadowHead;
    int16_t shadowCount;

    // Helper to calculate physical address of any record index
    uint16_t recordAddress(uint16_t index) {
        return base + sizeof(TableMeta) + (index * recordSize);
    }

public:
    EepromTable(I2C_eeprom& ee): eeprom(ee) {
    }
    bool begin( uint16_t baseAddr, uint16_t recSize, uint16_t maxRec, uint8_t bSz = 10)  {
        base=baseAddr;
        recordSize=recSize;
        maxRecords=maxRec;
        batchSize=bSz;
        shadowHead = 0;
        shadowCount = 0;
        eeprom.readBlock(base, (uint8_t*)&meta, sizeof(meta));
        format(); //for test 
        if (meta.magic != META_MAGIC) {
            format();
            return false;
        }
        return true;
    }

    void format() {
        meta.magic = META_MAGIC;
        meta.head = 0;
        meta.tail = 0;
        meta.count = 0;
        meta.baseID = 0;
        meta.flags = 0;
        meta.crc = 0;
        saveMeta();
        
        // Clear first page or whole table to enforce sessionID == 0 as empty
        uint8_t zeroBuf[64] = {0};
        uint16_t clearSize = (recordSize > 64) ? 64 : recordSize;
        for(uint16_t i = 0; i < maxRecords; i++) {
            eeprom.writeBlock(recordAddress(i), zeroBuf, clearSize);
        }
    }

    void saveMeta() {
        eeprom.writeBlock(base, (uint8_t*)&meta, sizeof(meta));
    }

    // --- NORMAL TABLE: APPEND QUEUE (Updated standard method) ---
    bool push(uint8_t* record) { 
        // Leave one slot empty to prevent full/empty ambiguity
        if (meta.count >= (maxRecords - 1)) {
            Serial.println(F("Warning: Buffer full! Push denied."));
            return false; 
        }

        // Write exactly at the next empty slot pointed by meta.head
        uint16_t addr = recordAddress(meta.head); 
        eeprom.writeBlock(addr, record, recordSize); 
        
        // Verification loop
        uint8_t verify[64];
        eeprom.readBlock(addr, verify, recordSize);
        for(uint8_t i = 0; i < recordSize; i++) {
            if(record[i] != verify[i]) {
                Serial.println(F("Error: EEPROM Write Verification Failed!"));
                return false;
            }
        }

        // Advance head to the next empty slot circularly
        meta.head = (meta.head + 1) % maxRecords; 
        meta.count++; 
        
        saveMeta(); 
        return true; 
    }

    // --- TIMESTAMP TABLE: TIMELINE WINDOW (Continuous Cyclic Fix) ---
    bool pushID(uint16_t recordID, uint8_t* record) {
        if (recordID == 0) {
            Serial.println(F("Error: recordID 0 is reserved for empty markers."));
            return false;
        }

        // Absolute initialization ONLY on first boot or format (when baseID is 0)
        if (meta.count == 0 && meta.baseID == 0) {
            meta.baseID = recordID;
            meta.tail = 0;
            meta.head = 1; 
            meta.count = 1;
            eeprom.writeBlock(recordAddress(0), record, recordSize);
            saveMeta();
            return true;
         }

        // If buffer was empty but we already have a running timeline window
        if (meta.count == 0) {
            meta.baseID = recordID;
            meta.tail = meta.head; // New timeline starts exactly where we left off
            meta.count = 1;
            
            uint16_t addr = recordAddress(meta.head);
            eeprom.writeBlock(addr, record, recordSize);
            
            meta.head = (meta.head + 1) % maxRecords; // Move head to next empty slot
            saveMeta();
            return true;
         }

        // Calculate offset relative to current baseID
        int16_t offset = (int16_t)recordID - (int16_t)meta.baseID;
        
        // Map offset directly from meta.tail
        int16_t index = (int16_t)meta.tail + offset;
        while (index < 0) index += maxRecords;
        index %= maxRecords;

        // Write the data to its mapped timeline position
        uint16_t addr = recordAddress(index);
        eeprom.writeBlock(addr, record, recordSize);

        if (offset >= meta.count) { 
            // Expanding timeline forward
            meta.head = (index + 1) % maxRecords;
            meta.count = offset + 1;
        } 
        else if (offset < 0) { 
            // Expanding timeline backward
            meta.tail = index;
            meta.baseID = recordID;
            meta.count += (-offset);
        }

        // Safety clip to prevent window overflow
        if (meta.count >= (maxRecords - 1)) {
            meta.count = maxRecords - 1;
            meta.flags |= 0x01; // Overflow flag
        }

        saveMeta();
        return true;
    }


    // --- SHADOW UPLOAD SYSTEM (Updated standard method) ---
    void beginUpload() {
        shadowHead = meta.tail; // Starts at oldest unsent record
        shadowCount = meta.count;
    }

    bool peek(uint8_t* destBuffer) {
        if (shadowCount <= 0) {
            return false; // No more records left to peek
        }

        // Read from current shadow index
        uint16_t addr = recordAddress(shadowHead);
        eeprom.readBlock(addr, destBuffer, recordSize);

        // Advance shadow head to next index for subsequent peeks
        shadowHead = (shadowHead + 1) % maxRecords;
        shadowCount--;
        return true;
    }

    void updateMeta() {
        // Commit upload progress safely into master metadata
        meta.tail = shadowHead;
        meta.count = shadowCount;
        saveMeta();
    }

    // --- UTILITIES ---
    bool readByIndex(uint16_t index, uint8_t* record) {
        if(index >= maxRecords) return false;
        eeprom.readBlock(recordAddress(index), record, recordSize);
        return true;
    }

    bool writeByIndex(uint16_t index, uint8_t* record) {
        if(index >= maxRecords)  return false;
        eeprom.writeBlock(recordAddress(index), record, recordSize);
        return true;
    }  

    void printMeta() {
        Serial.println(F("=== TABLE META ==="));
        Serial.print(F("head (next empty)=")); Serial.println(meta.head);
        Serial.print(F("tail (oldest unsent)=")); Serial.println(meta.tail);
        Serial.print(F("count="));             Serial.println(meta.count);
        Serial.print(F("baseID="));            Serial.println(meta.baseID);
        Serial.print(F("flags="));             Serial.println(meta.flags);
        Serial.print(F("maxRecords="));        Serial.println(maxRecords);
        Serial.println(F("=================="));
    }
    uint16_t count() { return meta.count; }
    uint8_t getUsage() {return (meta.count * 100) / maxRecords;}
};
