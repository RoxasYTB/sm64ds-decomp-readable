#include "base_types.h"
#include "engine/model/model_file.h"
#include "engine/animation/texture_srt_anim_file.h"

void bta_bind_to_model(struct BMDFile* model, BTAFile* file)
{
    int i;
    for (i = 0; i < file->num_material_records; i++) {
        BtaMaterialRecord* rec = &file->material_records[i];
        rec->material_id = bmd_find_material(model, rec->name);
    }
}
