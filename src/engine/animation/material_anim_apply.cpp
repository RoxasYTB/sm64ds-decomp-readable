#include "base_types.h"
#include "engine/model/model_base.h"
#include "engine/model/model_file.h"
#include "engine/animation/material_anim_file.h"
#include "nitro/os/os_cpu_mode.h"

#define BMA_COMP_DIFFUSE_R 0
#define BMA_COMP_DIFFUSE_G 1
#define BMA_COMP_DIFFUSE_B 2
#define BMA_COMP_AMBIENT_R 3
#define BMA_COMP_AMBIENT_G 4
#define BMA_COMP_AMBIENT_B 5
#define BMA_COMP_SPECULAR_R 6
#define BMA_COMP_SPECULAR_G 7
#define BMA_COMP_SPECULAR_B 8
#define BMA_COMP_EMISSION_R 9
#define BMA_COMP_EMISSION_G 10
#define BMA_COMP_EMISSION_B 11
#define BMA_COMP_ALPHA 12

#define BMA_MAT_NONE 0xffff
#define BMA_DIFF_AMB_SET_VERTEX_COLOR 0x8000
#define BMA_POLY_ALPHA_CLEAR 0xffe0ffffU

#define BMA_KEY(rec, comp) (file->keyValues[(rec)->keys[comp].firstKey + sel[(rec)->keys[comp].perFrame]])

void BMA_ApplyFrame(ModelComponents *model, BMA_File *file, unsigned short frame) {
    u16 sel[2];
    int i;
    BMAMaterialRecord *e;
    BMD_Material *mat;
    u32 c;
    u32 cb;

    sel[0] = 0;
    sel[1] = frame;
    for (i = 0; i < file->numMaterialRecords; i++) {
        e = &file->materialRecords[i];
        if (e->materialId == BMA_MAT_NONE)
            OS_Terminate();
        mat = &model->materials[e->materialId];

        mat->diffuseAmbient = BMA_DIFF_AMB_SET_VERTEX_COLOR;
        c = BMA_KEY(e, BMA_COMP_DIFFUSE_R);
        mat->diffuseAmbient |= c;
        c = BMA_KEY(e, BMA_COMP_DIFFUSE_G);
        mat->diffuseAmbient |= c << 5;
        c = BMA_KEY(e, BMA_COMP_DIFFUSE_B);
        mat->diffuseAmbient |= c << 10;
        c = BMA_KEY(e, BMA_COMP_AMBIENT_R);
        mat->diffuseAmbient |= c << 16;
        c = BMA_KEY(e, BMA_COMP_AMBIENT_G);
        mat->diffuseAmbient |= c << 21;
        c = BMA_KEY(e, BMA_COMP_AMBIENT_B);
        mat->diffuseAmbient |= c << 26;

        mat->specularEmission = 0;
        c = BMA_KEY(e, BMA_COMP_SPECULAR_R);
        mat->specularEmission |= c;
        c = BMA_KEY(e, BMA_COMP_SPECULAR_G);
        mat->specularEmission |= c << 5;
        c = BMA_KEY(e, BMA_COMP_SPECULAR_B);
        mat->specularEmission |= c << 10;
        c = BMA_KEY(e, BMA_COMP_EMISSION_R);
        mat->specularEmission |= c << 16;
        c = BMA_KEY(e, BMA_COMP_EMISSION_G);
        mat->specularEmission |= c << 21;
        cb = BMA_KEY(e, BMA_COMP_EMISSION_B);
        mat->specularEmission |= cb << 26;

        mat->flags &= BMA_POLY_ALPHA_CLEAR;
        c = BMA_KEY(e, BMA_COMP_ALPHA);
        mat->flags |= c << 16;
    }
}
