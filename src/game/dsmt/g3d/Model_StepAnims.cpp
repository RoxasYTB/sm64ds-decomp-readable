//cpp
#include "dExtModel_c.h"
#include "Ov007Model.h"

extern "C" void AnimPlayer_Update(void *);
extern "C" void BTP_ApplyFrame(void *, void *, unsigned int);
extern "C" void BTA_ApplyFrame(void *, void *, int);

/* Ticks the model's bone, texture-sequence and texture-SRT players and
 * applies each one's current frame of its animation. */
void Model_StepAnims(Ov007Model *self) {
    void *model = self->model;
    Ov007AnimPlayer *animPlayer;
    short anim;
    animPlayer = self->boneAnim;
    if (animPlayer) {
        AnimPlayer_Update(animPlayer);
        animPlayer = self->boneAnim;
        anim = animPlayer->anim;
        if (anim != -1) {
            ((ModelComponents *)model)->UpdateBones(self->boneAnims[anim], animPlayer->frame);
        }
    }
    animPlayer = self->texSeqAnim;
    if (animPlayer) {
        AnimPlayer_Update(animPlayer);
        animPlayer = self->texSeqAnim;
        anim = animPlayer->anim;
        if (anim != -1) {
            BTP_ApplyFrame(model, self->texSeqAnims[anim], animPlayer->frame);
        }
    }
    animPlayer = self->texSrtAnim;
    if (animPlayer) {
        AnimPlayer_Update(animPlayer);
        animPlayer = self->texSrtAnim;
        anim = animPlayer->anim;
        if (anim != -1) {
            BTA_ApplyFrame(model, self->texSrtAnims[anim], animPlayer->frame);
        }
    }
}
