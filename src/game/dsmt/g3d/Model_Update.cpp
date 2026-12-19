//cpp
#include "types.h"
#include "dExtModel_c.h"
#include "Ov007Model.h"

extern "C" void Model_BuildMatrix(Ov007Model *model, void *other);
extern void Model_StepAnims(Ov007Model *self);
extern void Model_BlendPose(Ov007Model *self);
void ModelComponents_UpdateWeightedMatrices(struct ModelComponents *model);

/* One frame of the model: builds its matrix against the view matrix
 * `other`, steps its animations and skins it; at half rate with flags & 2 the
 * in-between frames average this pose with the next one. */
void Model_Update(Ov007Model *self, void *other) {
    struct ModelComponents *model = self->model;
    int advance = 0;

    if (self->flags & OV007_MODEL_HALF_RATE_FILL) {
        Ov007AnimPlayer *animPlayer = self->boneAnim;
        if (animPlayer != 0) {
            if (animPlayer->anim != -1) {
                if (animPlayer->state == 0) {
                    if (animPlayer->anim == -1 || animPlayer->frame != animPlayer->frameCount - 1)
                        advance = 1;
                }
            }
        }
    }

    Model_BuildMatrix(self, other);
    if (self->animTick != 0) {
        Model_StepAnims(self);
        model->UpdateVertsUsingBones();
    } else if (advance != 0) {
        Ov007AnimPlayer *boneAnim = self->boneAnim;
        struct BCA_File **bones = self->boneAnims;
        model->UpdateBones(bones[boneAnim->anim], (u16)(boneAnim->frame + 1));
        model->transforms = self->nextTransforms;
        model->UpdateVertsUsingBones();
        unsigned int i = 0;
        model->transforms = self->transforms;
        while (i < model->modelFile->numBones) {
            Matrix4x3 *a = &self->transforms[i];
            Matrix4x3 *b = &self->nextTransforms[i];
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

    if (self->animTick != 0 || advance != 0) {
        if (self->blendFrames > 0)
            Model_BlendPose(self);
        if (model->modelFile->numWeightedMatrices != 0)
            ModelComponents_UpdateWeightedMatrices(model);
    }

    {
        int flags = self->flags;
        if ((flags & 1) == 0) {
            if ((flags & OV007_MODEL_HALF_RATE_FILL) == 0)
                return;
        }
        self->animTick = self->animTick == 0;
    }
}
