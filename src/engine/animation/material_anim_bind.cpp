#include "base_types.h"
#include "engine/model/model_file.h"
#include "engine/animation/material_anim_file.h"

void bma_bind_to_model(struct BMDFile* model, BMAFile* file)
{
    int i = 0;
    BmaMaterialRecord* rec = file->material_records;
    while (i < file->num_material_records) {
        rec->material_id = bmd_find_material(model, rec->name);
        i++;
        rec++;
    }
}
