#include "dExtSimpleModel_c.h"
#include "Ov007Model.h"

#include "Dst.h"
void Model_SetBlendBuffer(int *model, int blendBuffer);
extern "C" void Model_ResetPlacement(Ov007Model *model);

#define MATERIAL_TEX_PARAM_OFFSET 0x1c

extern "C" void Model_Init(Ov007Model *self) {
    ModelComponents *components = self->model;

    if ((self->flags & 8) == 0) {
        dExtSimpleModel_c::LoadTexAndPal(*components->modelFile);
    }
    ((RuntimeModel *)components)->BuildFromBmd((Desc *)components->modelFile, (ElemA *)self->transforms);
    if ((self->flags & 4) != 0) {
        Model_SetBlendBuffer((int *)components, (int)self->blendBuffer);
    }
    Model_ResetPlacement(self);

    {
        int materialCount = self->model->modelFile->numMaterials;
        int i = 0;
        if (materialCount > 0) {
            do {
                self->materialTexParams[i] =
                    *(int *)((unsigned char *)self->model->materials + i * (int)sizeof(struct BMD_Material) + MATERIAL_TEX_PARAM_OFFSET);
                i++;
            } while (i < materialCount);
        }
    }

    self->visible = 1;
    self->animTick = 1;
    self->blendFrameCount = 0;
    self->blendFrames = self->blendFrameCount;
}
