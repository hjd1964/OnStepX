// -----------------------------------------------------------------------------------
// telescope celestial object library
#pragma once

#include "../../../Common.h"

#if defined(MOUNT_PRESENT)

#include "../../../lib/convert/Convert.h"
#include "../../../lib/nv/NvIvPartition.h"
#include "../../../libApp/commands/ProcessCmds.h"

#if AXIS1_PEC == ON
  #define NV_LIBRARY_DATA_BASE NV_PEC_BUFFER_BASE + PEC_BUFFER_SIZE_LIMIT
#else
  #define NV_LIBRARY_DATA_BASE NV_PEC_BUFFER_BASE + 0
#endif

#pragma pack(1)
const int rec_size = 16;
typedef struct {
  char name[11]; // 11
  byte code;     // 1 (low 4 bits are object class, high are catalog #)
  uint16_t RA;   // 2
  uint16_t Dec;  // 2
} libRecBase_t;

typedef union {
  libRecBase_t libRec;
  byte libRecBytes[rec_size];
} libRec_t;
#pragma pack()

class Library
{
  public:
    bool init();

    bool command(char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply, CommandError *commandError);

    // select catalog by number (0 to 14)
    bool setCatalog(int num);

    // write current record from data
    // \param name: object name (to 12 chars)
    // \param code: object classification (0 to 15)
    // \param RA: in radians
    // \param Dec: in radians
    void writeVars(char* name, int code, double RA, double Dec);

    // read data for the current record
    // \param name: object name (to 12 chars)
    // \param code: object classification (0 to 15)
    // \param RA: in radians
    // \param Dec: in radians
    void readVars(char* name, int* code, double* RA, double* Dec);

    // move to catalogs first rec
    bool firstRec();

    // move to the catalog name rec
    bool nameRec();

    // move to the first unused record for this catalog
    bool firstFreeRec();

    // move to the previous record, if it exists
    bool prevRec();

    // move to the next record, if it exists
    bool nextRec();

    // move to the specified record (of this catalog), if it exists
    bool gotoRec(uint16_t num);

    // actual number of records for this catalog
    uint16_t recCount();

    // actual number of records for this library
    uint16_t recCountAll(bool *readSucceeded = nullptr);

    // clears this record
    void clearCurrentRec();

    // clears this library
    void clearLib();

    // clears all libraries    
    void clearAll();

    // number records available for this library
    uint16_t recFreeAll();

  private:
    // flag for successful initialization
    bool ready = false;

    // A failed read or any record mutation invalidates the free-count cache.
    bool freeCountValid = false;
    uint16_t cachedFreeCount = 0;
    uint32_t freeCountGeneration = 0;
    void invalidateFreeCount() { freeCountValid = false; ++freeCountGeneration; }

    // currently selected record#   
    uint16_t recPos;            

    // last record#
    uint16_t recMax;            

    // 16 byte record
    libRec_t list;

    libRec_t readRec(uint16_t address);
    void writeRec(uint16_t address, libRec_t data);
    void clearRec(uint16_t address);
    inline double degRange(double d) { while (d >= 360.0) d -= 360.0; while (d < 0.0)  d += 360.0; return d; }

    int catalog;

    IvPartition nvIv;
};

extern Library library;

#endif
