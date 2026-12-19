#include "base_types.h"
#include "engine/model/model_file.h"
#include "engine/animation/texture_srt_anim_file.h"

void BTA_BindToModel(struct BMD_File *model, BTA_File *file) {
    int i;
    for (i = 0; i < file->numMaterialRecords; i++) {
        BTAMaterialRecord *rec = &file->materialRecords[i];
        rec->materialId = BMD_FindMaterial(model, rec->name);
    }
}
