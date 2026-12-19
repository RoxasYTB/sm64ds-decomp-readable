#include "base_types.h"
#include "engine/model/model_file.h"
#include "engine/animation/texture_pattern_anim_file.h"

void btp_bind_to_model(struct BMDFile *model, BTPFile *file) {
    int i;
    BTPNameRecord *rec;

    rec = file->tex_records;
    for (i = 0; i < file->num_tex_records; i++, rec++) {
        rec->resource_id = bmd_find_texture(model, rec->name);
    }
    rec = file->pal_records;
    for (i = 0; i < file->num_pal_records; i++, rec++) {
        rec->resource_id = bmd_find_palette(model, rec->name);
    }
    for (i = 0; i < file->num_seq_records; i++) {
        file->seq_records[i].material_id = bmd_find_material(model, file->seq_records[i].name);
    }
}
