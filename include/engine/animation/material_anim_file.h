#ifndef PRIVATE_BMA_FILE_H
#define PRIVATE_BMA_FILE_H

#include "base_types.h"

typedef struct BMAKey {
    u8 pad_00;
    u8 perFrame;
    u16 firstKey;
} BMAKey;

typedef struct BMAMaterialRecord {
    u16 materialId;
    u16 pad_02;
    char *name;
    BMAKey keys[13];
} BMAMaterialRecord;

typedef struct BMA_File {
    u16 numFrames;
    u16 pad_02;
    u8 *keyValues;
    u16 numMaterialRecords;
    u16 pad_0a;
    BMAMaterialRecord *materialRecords;
} BMA_File;

typedef char BMAMaterialRecord_size_must_be_0x3c[sizeof(BMAMaterialRecord) == 0x3c ? 1 : -1];

struct ModelComponents;
struct BMD_File;

#ifdef __cplusplus
extern "C" {
#endif

void BMA_ApplyFrame(struct ModelComponents *model, BMA_File *file, unsigned short frame);
void BMA_BindToModel(struct BMD_File *model, BMA_File *file);

#ifdef __cplusplus
}
#endif
#endif
