#include "types.h"
#include "nitro/os/system.h"
/* The 13 channels of a material animation entry, in the order of the entry's comp[]. */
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
#define BMA_MAT_NONE 0xffff /* matIdx of an entry without a material: fatal */
#define BMA_DIFF_AMB_SET_VERTEX_COLOR 0x8000 /* bit 15 of diffAmb, set in every frame */
#define BMA_POLY_ALPHA_CLEAR 0xffe0ffffU /* clears the alpha, bits 16 to 20 of polyAttr */
struct MatAnimComp { u8 pad0; u8 which; u16 base; };
struct MatAnimEntry { u16 matIdx; u8 pad2[6]; struct MatAnimComp comp[BMA_NUM_COMPS]; };
struct Material { u8 pad0[0x24]; u32 polyAttr; u32 diffAmb; u32 specEmi; };
struct MatAnimData { u8 pad0[4]; u8 *values; u16 count; u8 pad_a[2]; struct MatAnimEntry *entries; };
struct Model { u8 pad0[4]; struct Material *materials; };

/* dExtAnmMaterial_c::Update's body: for each animated material, set its
   13 colour channels for this frame. Each channel's value is
   values[base + sel[which]], with sel {0, frame}, so a channel is either
   constant or one value per frame. They are packed in GX's layout:
   diffuse and ambient into diffAmb (with bit 15, set vertex colour),
   specular and emission into specEmi, and the alpha into polygon
   attribute bits 16-20. A material index of 0xffff crashes. */
void BMA_ApplyFrame(struct Model *model, struct MatAnimData *anim, unsigned short frame) {
    u16 sel[2];
    int i;
    struct MatAnimEntry *e;
    struct Material *mat;
    u32 c;
    u32 cb; /* channel 11 only: reusing c moves 7 words of register
               allocation, and inlining every read into its |= moves 53 */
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
