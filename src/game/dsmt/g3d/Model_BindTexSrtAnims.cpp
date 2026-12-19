#include "dExtModel_c.h"
#include "Ov007Model.h"
#include "dsmt/g3d.h"
#include "private/BTA_File.h"

void Model_BindTexSrtAnims(Ov007Model *model, struct BTA_File **files, int n) {
    int i;

    model->numTexSrtAnims = n;
    model->texSrtAnims = files;
    model->texSrtAnim = Ov007AnimPlayer::Create();
    for (i = 0; i < n; i++) {
        if (model->texSrtAnims[i])
            BTA_BindToModel(model->model->modelFile, model->texSrtAnims[i]);
    }
}
