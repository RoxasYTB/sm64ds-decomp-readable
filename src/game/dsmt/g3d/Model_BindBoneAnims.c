#include "Ov007Model.h"

extern void *AnimPlayer_Create(void);

void Model_BindBoneAnims(Ov007Model *model, struct BCA_File **files, int n) {
    model->numBoneAnims = n;
    model->boneAnims = files;
    model->boneAnim = AnimPlayer_Create();
}
