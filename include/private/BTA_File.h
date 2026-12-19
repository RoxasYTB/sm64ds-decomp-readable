#ifndef PRIVATE_BTA_FILE_H
#define PRIVATE_BTA_FILE_H

#include "types.h"

typedef struct BTAKeyRange {
    u16 numKeys;
    u16 firstKey;
} BTAKeyRange;

typedef struct BTAMaterialRecord {
    u16 materialId;
    u16 pad_02;
    char *name;
    BTAKeyRange scaleS;
    BTAKeyRange scaleT;
    BTAKeyRange rotation;
    BTAKeyRange transS;
    BTAKeyRange transT;
} BTAMaterialRecord;

typedef struct BTA_File {
    u16 numFrames;
    u16 pad_02;
    fx32 *keyScales;
    u16 *keyRotations;
    fx32 *keyTranslations;
    u16 numMaterialRecords;
    u16 pad_12;
    BTAMaterialRecord *materialRecords;
} BTA_File;

typedef char BTAMaterialRecord_size_must_be_0x1c[sizeof(BTAMaterialRecord) == 0x1c ? 1 : -1];

#endif
