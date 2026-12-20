#include "engine/model/model_simple.h"
#include "menu/gfx3d/menu_model.h"

#include "engine/model/model_draw_state.h"
#include "menu/gfx3d/gfx3d.h"

#define MATERIAL_TEX_PARAM_OFFSET 0x1c

void model_init(MenuModel* self)
{
    ModelParts* components = self->model;

    if ((self->flags & 8) == 0) {
        dExtSimpleModel_c::load_tex_and_pal(*components->model_file);
    }
    ((LiveModel*)components)
            ->build_from_bmd((BmdFileView*)components->model_file, (LiveMaterial*)self->transforms);
    if ((self->flags & 4) != 0) {
        model_set_blend_buffer((int*)components, (int)self->blend_buffer);
    }
    model_reset_placement(self);

    {
        int material_count = self->model->model_file->num_materials;
        int i = 0;
        if (material_count > 0) {
            do {
                self->material_tex_params[i]
                        = *(int*)((unsigned char*)self->model->materials + i * (int)sizeof(struct BMDMaterial)
                                  + MATERIAL_TEX_PARAM_OFFSET);
                i++;
            } while (i < material_count);
        }
    }

    self->visible = 1;
    self->anim_tick = 1;
    self->blend_frame_count = 0;
    self->blend_frames = self->blend_frame_count;
}
