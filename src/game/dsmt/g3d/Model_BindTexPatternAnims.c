#include "dExtModel_c.h"
#include "Ov007Model.h"

extern void *AnimPlayer_Create(void);
extern void BTP_BindToModel(struct BMD_File *model, struct BTP_File *file);

void Model_BindTexPatternAnims(Ov007Model *m, struct BTP_File **files, int n) {
    int i;

    m->numTexSeqAnims = n;
    m->texSeqAnims = files;
    m->texSeqAnim = AnimPlayer_Create();
    for (i = 0; i < n; i++) {
        if (m->texSeqAnims[i])
            BTP_BindToModel(m->model->modelFile, m->texSeqAnims[i]);
    }
}
