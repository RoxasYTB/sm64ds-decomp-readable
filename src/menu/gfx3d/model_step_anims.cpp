#include "engine/model/model_base.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "engine/animation/texture_pattern_anim_file.h"

void model_step_anims(MenuModel* self)
{
    ModelParts* model = self->model;
    MenuAnimPlayer* anim_player;
    short anim;
    anim_player = self->bone_anim;
    if (anim_player) {
        anim_player->refresh_frame();
        anim_player = self->bone_anim;
        anim = anim_player->anim;
        if (anim != -1) {
            model->update_bones(self->bone_anims[anim], anim_player->frame);
        }
    }
    anim_player = self->tex_seq_anim;
    if (anim_player) {
        anim_player->refresh_frame();
        anim_player = self->tex_seq_anim;
        anim = anim_player->anim;
        if (anim != -1) {
            btp_apply_frame(model, self->tex_seq_anims[anim], anim_player->frame);
        }
    }
    anim_player = self->tex_srt_anim;
    if (anim_player) {
        anim_player->refresh_frame();
        anim_player = self->tex_srt_anim;
        anim = anim_player->anim;
        if (anim != -1) {
            bta_apply_frame(model, self->tex_srt_anims[anim], anim_player->frame);
        }
    }
}
