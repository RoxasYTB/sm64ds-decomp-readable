#include "dExtModel_c.h"
#include "Ov007Model.h"

extern void *AnimPlayer_Create(void);
extern void func_02046b64(void *modelFile, void *file);

/* Binds the model's texture-SRT animations: n BTA files, a fresh
 * AnimPlayer_Create player, and each nonzero file prepared against the
 * model's BMD file. */
void Model_BindTexSrtAnims(Ov007Model *model, struct BTA_File **files, int n) {
    int i;

    model->numTexSrtAnims = n;
    model->texSrtAnims = files;
    model->texSrtAnim = AnimPlayer_Create();
    for (i = 0; i < n; i++) {
        if (model->texSrtAnims[i])
            func_02046b64(model->model->modelFile, model->texSrtAnims[i]);
    }
}
