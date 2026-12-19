#include "types.h"
#include "nitro/os/system.h"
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
#define BMA_NUM_COMPS 13
#define BMA_MAT_NONE 0xffff
#define BMA_DIFF_AMB_SET_VERTEX_COLOR 0x8000
#define BMA_POLY_ALPHA_CLEAR 0xffe0ffffU
struct MatAnimComp { u8 pad0; u8 which; u16 base; };
struct MatAnimEntry { u16 matIdx; u8 pad2[6]; struct MatAnimComp comp[BMA_NUM_COMPS]; };
struct Material { u8 pad0[0x24]; u32 polyAttr; u32 diffAmb; u32 specEmi; };
struct MatAnimData { u8 pad0[4]; u8 *values; u16 count; u8 pad_a[2]; struct MatAnimEntry *entries; };
struct Model { u8 pad0[4]; struct Material *materials; };

void BMA_ApplyFrame(struct Model *model, struct MatAnimData *anim, unsigned short frame) {
    u16 sel[2];
    int i;
    struct MatAnimEntry *e;
    struct Material *mat;
    u32 c;
    u32 cb; 
    sel[0] = 0;
    sel[1] = frame;

    for (i = 0; i < anim->count; i++) {
        e = &anim->entries[i];
        if (e->matIdx == BMA_MAT_NONE)
            OS_Terminate();

        mat = &model->materials[e->matIdx];
        mat->diffAmb = BMA_DIFF_AMB_SET_VERTEX_COLOR;

        c = anim->values[e->comp[BMA_COMP_DIFFUSE_R].base + sel[e->comp[BMA_COMP_DIFFUSE_R].which]];
        mat->diffAmb |= c;
        c = anim->values[e->comp[BMA_COMP_DIFFUSE_G].base + sel[e->comp[BMA_COMP_DIFFUSE_G].which]];
        mat->diffAmb |= c << 5;
        c = anim->values[e->comp[BMA_COMP_DIFFUSE_B].base + sel[e->comp[BMA_COMP_DIFFUSE_B].which]];
        mat->diffAmb |= c << 10;
        c = anim->values[e->comp[BMA_COMP_AMBIENT_R].base + sel[e->comp[BMA_COMP_AMBIENT_R].which]];
        mat->diffAmb |= c << 16;
        c = anim->values[e->comp[BMA_COMP_AMBIENT_G].base + sel[e->comp[BMA_COMP_AMBIENT_G].which]];
        mat->diffAmb |= c << 21;
        c = anim->values[e->comp[BMA_COMP_AMBIENT_B].base + sel[e->comp[BMA_COMP_AMBIENT_B].which]];
        mat->diffAmb |= c << 26;

        mat->specEmi = 0;
        c = anim->values[e->comp[BMA_COMP_SPECULAR_R].base + sel[e->comp[BMA_COMP_SPECULAR_R].which]];
        mat->specEmi |= c;
        c = anim->values[e->comp[BMA_COMP_SPECULAR_G].base + sel[e->comp[BMA_COMP_SPECULAR_G].which]];
        mat->specEmi |= c << 5;
        c = anim->values[e->comp[BMA_COMP_SPECULAR_B].base + sel[e->comp[BMA_COMP_SPECULAR_B].which]];
        mat->specEmi |= c << 10;
        c = anim->values[e->comp[BMA_COMP_EMISSION_R].base + sel[e->comp[BMA_COMP_EMISSION_R].which]];
        mat->specEmi |= c << 16;
        c = anim->values[e->comp[BMA_COMP_EMISSION_G].base + sel[e->comp[BMA_COMP_EMISSION_G].which]];
        mat->specEmi |= c << 21;
        cb = anim->values[e->comp[BMA_COMP_EMISSION_B].base + sel[e->comp[BMA_COMP_EMISSION_B].which]];
        mat->specEmi |= cb << 26;

        mat->polyAttr &= BMA_POLY_ALPHA_CLEAR;
        c = anim->values[e->comp[BMA_COMP_ALPHA].base + sel[e->comp[BMA_COMP_ALPHA].which]];
        mat->polyAttr |= c << 16;
    }
}
