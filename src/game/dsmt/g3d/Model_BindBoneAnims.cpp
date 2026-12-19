#include "Ov007Model.h"
#include "dsmt/g3d.h"

void Model_BindBoneAnims(Ov007Model *model, struct BCA_File **files, int n) {
    model->numBoneAnims = n;
    model->boneAnims = files;
    model->boneAnim = Ov007AnimPlayer::Create();
}
