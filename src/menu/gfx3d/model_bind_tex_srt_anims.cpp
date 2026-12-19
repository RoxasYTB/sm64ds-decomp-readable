#include "engine/model/model_base.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"
#include "engine/animation/texture_srt_anim_file.h"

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
