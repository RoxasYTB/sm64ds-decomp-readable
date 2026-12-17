//cpp
#include "types.h"
#include "dExtModel_c.h"
#include "Ov007Model.h"

extern "C" void Model_BuildMatrix(Ov007Model *m, void *other);
extern void Model_StepAnims(Ov007Model *m);
extern void Model_BlendPose(Ov007Model *m);
void func_02044dc4(struct ModelComponents *model);

/* One frame of the model: builds its matrix against the view matrix
 * `other`, steps its animations and skins it; at half rate with flags & 2 the
 * in-between frames average this pose with the next one. */
void Model_Update(Ov007Model *m, void *other) {
    struct ModelComponents *model = m->model;
    int advance = 0;

    if (m->flags & 2) {
        Ov007AnimPlayer *animPlayer = m->boneAnim;
        if (animPlayer != 0) {
            if (animPlayer->anim != -1) {
                if (animPlayer->state == 0) {
                    if (animPlayer->anim == -1 || animPlayer->frame != animPlayer->frameCount - 1)
                        advance = 1;
                }
            }
        }
    }

    Model_BuildMatrix(m, other);
    if (m->animTick != 0) {
        Model_StepAnims(m);
        model->UpdateVertsUsingBones();
    } else if (advance != 0) {
        Ov007AnimPlayer *o = m->boneAnim;
        struct BCA_File **bones = m->boneAnims;
        model->UpdateBones(bones[o->anim], (u16)(o->frame + 1));
        model->transforms = m->nextTransforms;
        model->UpdateVertsUsingBones();
        unsigned int i = 0;
        model->transforms = m->transforms;
        while (i < model->modelFile->numBones) {
            Matrix4x3 *a = &m->transforms[i];
            Matrix4x3 *b = &m->nextTransforms[i];
            a->r.m[0][0] = (a->r.m[0][0] + b->r.m[0][0]) / 2;
            a->r.m[0][1] = (a->r.m[0][1] + b->r.m[0][1]) / 2;
            a->r.m[0][2] = (a->r.m[0][2] + b->r.m[0][2]) / 2;
            a->r.m[1][0] = (a->r.m[1][0] + b->r.m[1][0]) / 2;
            a->r.m[1][1] = (a->r.m[1][1] + b->r.m[1][1]) / 2;
            a->r.m[1][2] = (a->r.m[1][2] + b->r.m[1][2]) / 2;
            a->r.m[2][0] = (a->r.m[2][0] + b->r.m[2][0]) / 2;
            a->r.m[2][1] = (a->r.m[2][1] + b->r.m[2][1]) / 2;
            a->r.m[2][2] = (a->r.m[2][2] + b->r.m[2][2]) / 2;
            a->t.x = (a->t.x + b->t.x) / 2;
            a->t.y = (a->t.y + b->t.y) / 2;
            a->t.z = (a->t.z + b->t.z) / 2;
            i++;
        }
    }

    if (m->animTick != 0 || advance != 0) {
        if (m->blendFrames > 0)
            Model_BlendPose(m);
        if (model->modelFile->numWeightedMatrices != 0)
            func_02044dc4(model);
    }

    {
        int flags = m->flags;
        if ((flags & 1) == 0) {
            if ((flags & 2) == 0)
                return;
        }
        m->animTick = m->animTick == 0;
    }
}
