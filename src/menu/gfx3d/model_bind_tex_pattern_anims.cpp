#include "engine/model/model_base.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"
#include "engine/animation/texture_pattern_anim_file.h"

void Model_BindTexPatternAnims(Ov007Model *m, struct BTP_File **files, int n) {
    int i;

    m->numTexSeqAnims = n;
    m->texSeqAnims = files;
    m->texSeqAnim = Ov007AnimPlayer::Create();
    for (i = 0; i < n; i++) {
        if (m->texSeqAnims[i])
            BTP_BindToModel(m->model->modelFile, m->texSeqAnims[i]);
    }
}
