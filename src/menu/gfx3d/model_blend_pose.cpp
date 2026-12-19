#include "engine/model/model_base.h"
#include "menu/gfx3d/menu_model.h"
#include "nitro/fx/fx_coprocessor.h"
#include "menu/gfx3d/gfx3d.h"

void model_blend_pose(Ov007Model* m)
{
    ModelComponents* model = m->model;
    Ov007AnimPlayer* anim_player = m->blend_anim;
    BCAFile* entry = m->bone_anims[anim_player->anim];
    int quot = FX_DivS32(m->blend_frames << 12, m->blend_frame_count);

    if (m->anim_tick != 0)
        m->blend_anim->Update();

    anim_player = m->blend_anim;
    if (anim_player->anim != -1)
        model->update_bones(entry, anim_player->frame);

    model->blend_bones(quot);

    if (m->anim_tick == 0)
        return;

    m->blend_frames -= 1;
    if (m->blend_frames <= 0)
        m->blend_frames = 0;
}
