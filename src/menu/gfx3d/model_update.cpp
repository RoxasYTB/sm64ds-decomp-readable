#include "base_types.h"
#include "engine/model/model_base.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"

void model_update(MenuModel* self, void* other)
{
    struct ModelParts* model = self->model;
    int advance_value = 0;

    if (self->flags & OV007_MODEL_HALF_RATE_FILL) {
        MenuAnimPlayer* anim_player = self->bone_anim;
        if (anim_player != 0) {
            if (anim_player->anim != -1) {
                if (anim_player->state == 0) {
                    if (anim_player->anim == -1 || anim_player->frame != anim_player->frameCount - 1)
                        advance_value = 1;
                }
            }
        }
    }

    model_build_matrix(self, static_cast<Mat4x3*>(other));
    if (self->anim_tick != 0) {
        model_step_anims(self);
        model->update_verts_using_bones();
    } else if (advance_value != 0) {
        MenuAnimPlayer* bone_anim = self->bone_anim;
        struct BCAFile** bones = self->bone_anims;
        model->update_bones(bones[bone_anim->anim], (u16)(bone_anim->frame + 1));
        model->transforms = self->next_transforms;
        model->update_verts_using_bones();
        unsigned int i = 0;
        model->transforms = self->transforms;
        while (i < model->model_file->num_bones) {
            Mat4x3* a = &self->transforms[i];
            Mat4x3* other_mtx = &self->next_transforms[i];
            a->r.m[0][0] = (a->r.m[0][0] + other_mtx->r.m[0][0]) / 2;
            a->r.m[0][1] = (a->r.m[0][1] + other_mtx->r.m[0][1]) / 2;
            a->r.m[0][2] = (a->r.m[0][2] + other_mtx->r.m[0][2]) / 2;
            a->r.m[1][0] = (a->r.m[1][0] + other_mtx->r.m[1][0]) / 2;
            a->r.m[1][1] = (a->r.m[1][1] + other_mtx->r.m[1][1]) / 2;
            a->r.m[1][2] = (a->r.m[1][2] + other_mtx->r.m[1][2]) / 2;
            a->r.m[2][0] = (a->r.m[2][0] + other_mtx->r.m[2][0]) / 2;
            a->r.m[2][1] = (a->r.m[2][1] + other_mtx->r.m[2][1]) / 2;
            a->r.m[2][2] = (a->r.m[2][2] + other_mtx->r.m[2][2]) / 2;
            a->t.x = (a->t.x + other_mtx->t.x) / 2;
            a->t.y = (a->t.y + other_mtx->t.y) / 2;
            a->t.z = (a->t.z + other_mtx->t.z) / 2;
            i++;
        }
    }

    if (self->anim_tick != 0 || advance_value != 0) {
        if (self->blend_frames > 0)
            model_blend_pose(self);
        if (model->model_file->num_weighted_matrices != 0)
            model_components_update_weighted_matrices(model);
    }

    {
        int flags = self->flags;
        if ((flags & 1) == 0) {
            if ((flags & OV007_MODEL_HALF_RATE_FILL) == 0)
                return;
        }
        self->anim_tick = self->anim_tick == 0;
    }
}
