#ifndef PRIVATE_BTP_FILE_H
#define PRIVATE_BTP_FILE_H

#include "base_types.h"

typedef struct BTPNameRecord {
    u16 resourceId;
    u16 pad_02;
    char *name;
} BTPNameRecord;

typedef struct BTPSeqRecord {
    u16 materialId;
    u16 pad_02;
    char *name;
    u16 numKeys;
    u16 firstKey;
} BTPSeqRecord;

typedef struct BTP_File {
    u16 numFrames;
    u16 numTexRecords;
    BTPNameRecord *texRecords;
    u16 numPalRecords;
    u16 pad_0a;
    BTPNameRecord *palRecords;
    u16 *keyFrames;
    u16 *keyTexIndices;
    u16 *keyPalIndices;
    u16 numSeqRecords;
    u16 pad_1e;
    BTPSeqRecord *seqRecords;
} BTP_File;

typedef char BTPNameRecord_size_must_be_8[sizeof(BTPNameRecord) == 8 ? 1 : -1];
typedef char BTPSeqRecord_size_must_be_0xc[sizeof(BTPSeqRecord) == 0xc ? 1 : -1];
typedef char BTP_File_size_must_be_0x24[sizeof(BTP_File) == 0x24 ? 1 : -1];

struct ModelComponents;
struct BMD_File;

#ifdef __cplusplus
extern "C" {
#endif

void BTP_ApplyFrame(struct ModelComponents *model, struct BTP_File *file, unsigned int frame);
void BTP_BindToModel(struct BMD_File *model, BTP_File *file);

#ifdef __cplusplus
}
#endif

#endif
