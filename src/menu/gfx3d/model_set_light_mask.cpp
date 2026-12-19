#include "menu/gfx3d/menu_model.h"
#include "engine/model/model_base.h"
#include "engine/model/model_file.h"
#include "menu/gfx3d/gfx3d.h"

#define MATERIAL_LIGHT_MASK 15

void model_set_light_mask(Ov007Model* self, unsigned int lights)
{
    int i;
    struct ModelComponents* m = self->model;
    int n = m->model_file->num_materials;
    for (i = 0; i < n; i++) {
        u32* flags = &m->materials[i].flags;
        *flags = (*flags & ~MATERIAL_LIGHT_MASK) | lights;
    }
}
