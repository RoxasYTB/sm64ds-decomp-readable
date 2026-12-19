#include "base_types.h"
#include "engine/model/model_base.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "nitro/os/os_cpu_mode.h"

#define BTA_NO_MATERIAL 0xffff

struct MaterialState {
    char pad_00[8];
    fx32 texScaleS;
    fx32 texScaleT;
    u16 texRotation;
    u16 pad_12;
    fx32 texTransS;
    fx32 texTransT;
    char pad_1c[0x30 - 0x1c];
};

void BTA_ApplyFrame(struct ModelComponents *model, BTA_File *file, int frame) {
    int i;
    for (i = 0; i < file->numMaterialRecords; i++) {
        BTAMaterialRecord *rec = &file->materialRecords[i];
        struct MaterialState *mat;
        if (rec->materialId == BTA_NO_MATERIAL)
            OS_Terminate();
        mat = &((struct MaterialState *)model->materials)[rec->materialId];
        model->SetMaterialTexCoordGen(1, rec->materialId);
        if (rec->scaleS.numKeys == 1)
            mat->texScaleS = file->keyScales[rec->scaleS.firstKey];
        else
            mat->texScaleS = file->keyScales[rec->scaleS.firstKey + frame];
        if (rec->scaleT.numKeys == 1)
            mat->texScaleT = file->keyScales[rec->scaleT.firstKey];
        else
            mat->texScaleT = file->keyScales[rec->scaleT.firstKey + frame];
        if (rec->rotation.numKeys == 1)
            mat->texRotation = file->keyRotations[rec->rotation.firstKey];
        else
            mat->texRotation = file->keyRotations[rec->rotation.firstKey + frame];
        if (rec->transS.numKeys == 1)
            mat->texTransS = file->keyTranslations[rec->transS.firstKey];
        else
            mat->texTransS = file->keyTranslations[rec->transS.firstKey + frame];
        if (rec->transT.numKeys == 1)
            mat->texTransT = file->keyTranslations[rec->transT.firstKey];
        else
            mat->texTransT = file->keyTranslations[rec->transT.firstKey + frame];
    }
}
