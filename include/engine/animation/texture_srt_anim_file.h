#ifndef PRIVATE_BTA_FILE_H
#define PRIVATE_BTA_FILE_H

#include "base_types.h"

typedef struct BTAKeyRange {
    u16 num_keys;
    u16 first_key;
} BTAKeyRange;

typedef struct BTAMaterialRecord {
    u16 material_id;
    u16 pad_02;
    char* name;
    BTAKeyRange scale_s;
    BTAKeyRange scale_t;
    BTAKeyRange rotation;
    BTAKeyRange trans_s;
    BTAKeyRange trans_t;
} BTAMaterialRecord;

typedef struct BTAFile {
    u16 num_frames;
    u16 pad_02;
    fx32* key_scales;
    u16* key_rotations;
    fx32* key_translations;
    u16 num_material_records;
    u16 pad_12;
    BTAMaterialRecord* material_records;
} BTAFile;

typedef char BTAMaterialRecordSizeMustBe0x1c[sizeof(BTAMaterialRecord) == 0x1c ? 1 : -1];

struct ModelComponents;
struct BMDFile;

#ifdef __cplusplus
extern "C" {
#endif

void bta_apply_frame(struct ModelComponents* model, BTAFile* file, int frame);
void bta_bind_to_model(struct BMDFile* model, BTAFile* file);

#ifdef __cplusplus
}
#endif

#endif
