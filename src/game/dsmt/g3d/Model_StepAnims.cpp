//cpp
#include "dExtModel_c.h"
#include "Ov007Model.h"

extern "C" void AnimPlayer_Update(void *);
extern "C" void func_02046bbc(void *, void *, unsigned int);
extern "C" void func_020469e8(void *, void *, int);

/* Ticks the model's bone, texture-sequence and texture-SRT players and
 * applies each one's current frame of its animation. */
void Model_StepAnims(Ov007Model *m) {
    void *model = m->model;
    Ov007AnimPlayer *animPlayer;
    short idx;
    animPlayer = m->boneAnim;
    if (animPlayer) {
        AnimPlayer_Update(animPlayer);
        animPlayer = m->boneAnim;
        idx = animPlayer->anim;
        if (idx != -1) {
            ((ModelComponents *)model)->UpdateBones(m->boneAnims[idx], animPlayer->frame);
        }
    }
    animPlayer = m->texSeqAnim;
    if (animPlayer) {
        AnimPlayer_Update(animPlayer);
        animPlayer = m->texSeqAnim;
        idx = animPlayer->anim;
        if (idx != -1) {
            func_02046bbc(model, m->texSeqAnims[idx], animPlayer->frame);
        }
    }
    animPlayer = m->texSrtAnim;
    if (animPlayer) {
        AnimPlayer_Update(animPlayer);
        animPlayer = m->texSrtAnim;
        idx = animPlayer->anim;
        if (idx != -1) {
            func_020469e8(model, m->texSrtAnims[idx], animPlayer->frame);
        }
    }
}
