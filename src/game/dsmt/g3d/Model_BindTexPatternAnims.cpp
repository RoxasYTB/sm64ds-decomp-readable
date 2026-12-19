#include "dExtModel_c.h"
#include "Ov007Model.h"
#include "dsmt/g3d.h"
#include "private/BTP_File.h"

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
