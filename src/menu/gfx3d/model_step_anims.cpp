#include "engine/model/model_base.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "engine/animation/texture_pattern_anim_file.h"

void Model_StepAnims(Ov007Model *self) {
    ModelComponents *model = self->model;
    Ov007AnimPlayer *animPlayer;
    short anim;
    animPlayer = self->boneAnim;
    if (animPlayer) {
        animPlayer->Update();
        animPlayer = self->boneAnim;
        anim = animPlayer->anim;
        if (anim != -1) {
            model->UpdateBones(self->boneAnims[anim], animPlayer->frame);
        }
    }
    animPlayer = self->texSeqAnim;
    if (animPlayer) {
        animPlayer->Update();
        animPlayer = self->texSeqAnim;
        anim = animPlayer->anim;
        if (anim != -1) {
            BTP_ApplyFrame(model, self->texSeqAnims[anim], animPlayer->frame);
        }
    }
    animPlayer = self->texSrtAnim;
    if (animPlayer) {
        animPlayer->Update();
        animPlayer = self->texSrtAnim;
        anim = animPlayer->anim;
        if (anim != -1) {
            BTA_ApplyFrame(model, self->texSrtAnims[anim], animPlayer->frame);
        }
    }
}
