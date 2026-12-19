#ifndef PRIVATE_BTP_FILE_H
#define PRIVATE_BTP_FILE_H

#include "base_types.h"

typedef struct BTPNameRecord {
    u16 resource_id;
    u16 pad_02;
    char* name;
} BTPNameRecord;

typedef struct BTPSeqRecord {
    u16 material_id;
    u16 pad_02;
    char* name;
    u16 num_keys;
    u16 first_key;
} BTPSeqRecord;

typedef struct BTPFile {
    u16 num_frames;
    u16 num_tex_records;
    BTPNameRecord* tex_records;
    u16 num_pal_records;
    u16 pad_0a;
    BTPNameRecord* pal_records;
    u16* key_frames;
    u16* key_tex_indices;
    u16* key_pal_indices;
    u16 num_seq_records;
    u16 pad_1e;
    BTPSeqRecord* seq_records;
} BTPFile;

typedef char BTPNameRecordSizeMustBe8[sizeof(BTPNameRecord) == 8 ? 1 : -1];
typedef char BTPSeqRecordSizeMustBe0xc[sizeof(BTPSeqRecord) == 0xc ? 1 : -1];
typedef char BTPFileSizeMustBe0x24[sizeof(BTPFile) == 0x24 ? 1 : -1];

struct ModelComponents;
struct BMDFile;

#ifdef __cplusplus
extern "C" {
#endif

void btp_apply_frame(struct ModelComponents* model, struct BTPFile* file, unsigned int frame);
void btp_bind_to_model(struct BMDFile* model, BTPFile* file);

#ifdef __cplusplus
}
#endif

#endif
