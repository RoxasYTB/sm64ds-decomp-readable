#ifndef PRIVATE_BMA_FILE_H
#define PRIVATE_BMA_FILE_H

#include "base_types.h"

typedef struct BmaKey {
    u8 pad_00;
    u8 per_frame;
    u16 first_key;
} BmaKey;

typedef struct BmaMaterialRecord {
    u16 material_id;
    u16 pad_02;
    char* name;
    BmaKey keys[13];
} BmaMaterialRecord;

typedef struct BMAFile {
    u16 num_frames;
    u16 pad_02;
    u8* key_values;
    u16 num_material_records;
    u16 pad_0a;
    BmaMaterialRecord* material_records;
} BMAFile;

typedef char BMAMaterialRecordSizeMustBe0x3c[sizeof(BmaMaterialRecord) == 0x3c ? 1 : -1];

struct ModelParts;
struct BMDFile;

#ifdef __cplusplus
extern "C" {
#endif

void bma_apply_frame(struct ModelParts* model, BMAFile* file, unsigned short frame);
void bma_bind_to_model(struct BMDFile* model, BMAFile* file);

#ifdef __cplusplus
}
#endif
#endif
