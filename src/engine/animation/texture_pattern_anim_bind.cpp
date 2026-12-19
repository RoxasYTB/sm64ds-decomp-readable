#include "base_types.h"
#include "engine/model/model_file.h"
#include "engine/animation/texture_pattern_anim_file.h"

void BTP_BindToModel(struct BMD_File *model, BTP_File *file) {
    int i;
    BTPNameRecord *rec;

    rec = file->texRecords;
    for (i = 0; i < file->numTexRecords; i++, rec++) {
        rec->resourceId = BMD_FindTexture(model, rec->name);
    }
    rec = file->palRecords;
    for (i = 0; i < file->numPalRecords; i++, rec++) {
        rec->resourceId = BMD_FindPalette(model, rec->name);
    }
    for (i = 0; i < file->numSeqRecords; i++) {
        file->seqRecords[i].materialId = BMD_FindMaterial(model, file->seqRecords[i].name);
    }
}
