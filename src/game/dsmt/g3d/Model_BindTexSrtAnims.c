#include "dExtModel_c.h"
#include "Ov007Model.h"

extern void *AnimPlayer_Create(void);
extern void BTA_BindToModel(void *modelFile, void *file);

void Model_BindTexSrtAnims(Ov007Model *model, struct BTA_File **files, int n) {
    int i;

    model->numTexSrtAnims = n;
    model->texSrtAnims = files;
    model->texSrtAnim = AnimPlayer_Create();
    for (i = 0; i < n; i++) {
        if (model->texSrtAnims[i])
            BTA_BindToModel(model->model->modelFile, model->texSrtAnims[i]);
    }
}
