#include "base_types.h"
#include "engine/model/model_file.h"
#include "engine/animation/material_anim_file.h"

void BMA_BindToModel(struct BMD_File *model, BMA_File *file) {
    int i = 0;
    BMAMaterialRecord *rec = file->materialRecords;
    while (i < file->numMaterialRecords) {
        rec->materialId = BMD_FindMaterial(model, rec->name);
        i++;
        rec++;
    }
}
