//cpp
/* Model4 -- VRAM upload for a BMD model.
 *
 * Not part of src/engine/model/d_ext_model.cpp: Matrix3x3_NormalizeRows sits between that TU
 * and this run; dExtAnmTexPat_c::UpdateFileOffsets follows it.
 * The name is the tree's dExtSimpleModel_c class plus the numeric suffix already used
 * for a second translation unit (Juan 2026-10-11).
 *
 * mwccarm's default deferred codegen emits .text in reverse source order, so
 * the definitions are highest address first. Do not reorder.
 */

#include "dExtSimpleModel_c.h"
#include "Dst.h"
#include "nitro/gx/g3x.h"
#include "nitro/gx/gx_vramcnt.h"
#include "nitro/gx/gx_load.h"
#include "msl/string.h"
#include "GX.h"
#include "nitro/os/tcm.h"
#include "nitro/os/system.h"

#define MAT_TEXFMT_PLTT4    2          /* the 4-colour palette format: texel data is read in 8-byte units */
#define MAT_FLAGS_OFFSET    0x1c       /* the flags word inside a material record */
#define MAT_RECORD_SIZE     0x30
#define MAT_TEXGEN_SHIFT    30         /* texture coordinate generation mode, bits 30-31 */
#define MAT_TEXGEN_MASK     0xc0000000
#define MAT_PAL_SMALL_MAX   8          /* palettes this small are packed in 8-byte blocks */


/* BMD_Material::flags is a POLYGON_ATTR word (bits as the hardware register) */
#define MAT_POLYMODE_MASK   0x30       /* polygon mode, bits 4-5 */
#define MAT_POLYMODE_SHADOW 0x30       /* mode 3: a shadow polygon */
#define MAT_RENDER_BACK     0x40       /* draw back faces */
#define MAT_RENDER_FRONT    0x80       /* draw front faces */
#define MAT_ALPHA_MASK      0x1f0000   /* alpha, bits 16-20 */
#define MAT_POLYID_MASK     0x3f000000 /* polygon ID, bits 24-29 */
#define MAT_DIFFUSE_MASK    0x7fff     /* the diffuse colour of diffuseAmbient (the ambient is above it) */
#define MAT_LOW_HALF_MASK   0xffff
/* texture format and VRAM address of a texture's flags (TEXIMAGE_PARAM) */
#define MAT_TEXFMT_SHIFT    26
#define MAT_TEXFMT_MASK     7
#define MAT_TEXFMT_COMP4X4  5          /* the 4x4-texel compressed format */
#define MAT_PAL_ROUND_16    0xf        /* a VRAM palette block is rounded up to 16 bytes... */
#define MAT_PAL_MASK_16     0xfff0     /* ...and held to 16 bits */
#define MAT_PAL_ROUND_8     7          /* the small blocks round up to 8 bytes */
#define MAT_PAL_MASK_8      0xfff8

/* The texture and palette VRAM allocators. Each value is a VRAM offset.
   InitialiseVramGlobals resets them, and the getters below hand them to
   other allocators. Texture VRAM has two free spans:
   - [sVramTex4x4TexelDataStart, sVramTex4x4TexelDataEnd) starts as slot 0
     (0..0x20000). 4x4-compressed texels grow up from the bottom, and plain
     textures may be taken down from the top (GetVramOffset).
   - [sVramTex4x4IndexDataStart, sVramTexEnd) starts at slot 1
     (0x20000..GX_GetSizeOfTex()). The 4x4 index data grows up from the
     bottom at half the texel rate, and plain textures are taken down from
     the top.
   sVramTexSize counts the texture bytes loaded. Palettes grow up from
   sVramPalStart and are taken down from sVramPalEnd.
   Most names are the community map's (VRAM_Tex4x4_TexelData_Start and so
   on). sVramTex4x4TexelDataEnd is coined: the community map calls it
   VRAM_Tex4x4_MaxSize, but it is an offset that GetVramOffset lowers, not
   a size. */
extern "C" {
extern u32 sVramTex4x4TexelDataStart;
extern u32 sVramPalStart;
extern u32 sVramPalEnd;
extern u32 sVramTexEnd;
extern u32 sVramTex4x4IndexDataStart;
extern u32 sVramTexSize;
extern u32 sVramTex4x4TexelDataEnd;
}

#define REBASE(p) ((char *)(p) + base)
void dExtSimpleModel_c::UpdateFileOffsets(BMD_File &file) {
    u32 i;
    int k;
    int base = (int)&file;

    if (file.bones) file.bones = (BMD_Bone *)REBASE(file.bones);
    for (i = 0; i < file.numBones; i++) {
        BMD_Bone *b = file.bones + i;
        if (b->name) b->name = REBASE(b->name);
        if (b->materialIds) b->materialIds = (u8 *)REBASE(b->materialIds);
        if (b->displayListIds)
            b->displayListIds = (u8 *)REBASE(b->displayListIds);
    }

    if (file.displayListGroups)
        file.displayListGroups = (BMD_DisplayListGroup *)REBASE(file.displayListGroups);
    for (i = 0; i < file.numDisplayListGroups; i++) {
        BMD_DisplayListGroup *g = file.displayListGroups + i;
        if (g->lists) g->lists = (BMD_DisplayList *)((int)g->lists + base);
        for (k = 0; k < (int)g->numLists; k++) {
            BMD_DisplayList *d = g->lists + k;
            if (d->transformIds) d->transformIds = (void *)((int)d->transformIds + base);
            if (d->data) d->data = (void *)((int)d->data + base);
        }
    }

    if (file.textures) file.textures = (BMD_Texture *)REBASE(file.textures);
    for (i = 0; i < file.numTextures; i++) {
        BMD_Texture *e = file.textures + i;
        if (e->name) e->name = REBASE(e->name);
        if (e->data) e->data = REBASE(e->data);
    }

    if (file.palettes) file.palettes = (BMD_Palette *)REBASE(file.palettes);
    for (i = 0; i < file.numPalettes; i++) {
        BMD_Palette *e = file.palettes + i;
        if (e->name) e->name = REBASE(e->name);
        if (e->data) e->data = REBASE(e->data);
    }

    if (file.materials) file.materials = (BMD_Material *)REBASE(file.materials);
    for (i = 0; i < file.numMaterials; i++) {
        BMD_Material *e = file.materials + i;
        if (e->name) e->name = REBASE(e->name);
    }

    if (file.transformBoneMap)
        file.transformBoneMap = (u16 *)REBASE(file.transformBoneMap);
    if (file.numWeightedMatrices == 0)
        return;
    if (file.skin)
        file.skin = REBASE(file.skin);
    {
        void **e = (void **)file.skin;
        if (e[0]) e[0] = REBASE(e[0]);
        if (e[1]) e[1] = REBASE(e[1]);
        if (e[2]) e[2] = REBASE(e[2]);
        if (e[3]) e[3] = REBASE(e[3]);
    }
}
#undef REBASE

extern "C" int BMD_FindMaterial(const void *tbl, const char *name) {
    const BMD_File *t = (const BMD_File *)tbl;
    u32 count = t->numMaterials;
    u32 i = 0;
    if (i < count) {
        BMD_Material *entry = t->materials;
        while (1)
        {
            if (strcmp(entry->name, name) == 0)
                return i;
            i++;
            entry++;
            if (i >= t->numMaterials)
                break;
        }
    }
    OS_Terminate();
    return -1;
}

extern "C" int BMD_GetTransformBufferSize(void *p) {
    BMD_File *s = (BMD_File *)p;
    int a = s->numBones;
    int b = s->numWeightedMatrices;
    int c = s->numMaterials;
    int t = (int)&((Matrix4x3 *)0)[a + b];
    t += c * 0x30;
    t += a * 0x34;
    return t;
}

typedef struct SrcA {
    int f0, f4, f8, fc, f10;
    u16 f14, f16;
    int f18, f1c, f20, f24, f28, f2c;
} SrcA;

typedef struct ElemA {
    int f0, f4, f8, fc;
    u16 f10, f12;
    int f14, f18, f1c, f20, f24, f28, f2c;
} ElemA;

typedef struct SrcB {
    int f0, f4;
    s16 f8, fa;
    int fc, f10, f14, f18;
    u16 f1c, f1e, f20, f22;
    int f24, f28, f2c, f30, f34, f38, f3c;
} SrcB;

typedef struct ElemB {
    int f0, f4, f8, fc, f10, f14;
    u16 f18, f1a, f1c, f1e;
    int f20, f24, f28, f2c;
    u16 f30, f32;
} ElemB;

typedef struct T14 {
    int f0, f4, f8, fc, f10;
} T14;

typedef struct T16 {
    int f0, f4, f8, fc;
} T16;

typedef struct Desc {
    int f0;
    u32 f4;
    SrcB *f8;
    int fc, f10, f14;
    T14 *f18;
    int f1c;
    T16 *f20;
    u32 f24;
    SrcA *f28;
    int f2c;
    int f30;
} Desc;

void RuntimeModel::BuildFromBmd(Desc *h, ElemA *arr) {
    u32 i;
    ElemA *p;
    SrcB *s2;
    ElemB *e2;

    p = arr;
    this->f0 = h;
    this->f10 = 0;
    this->fc = p;
    p += h->f4 + h->f30;
    this->f4 = p;
    p += h->f24;
    for (i = 0; i < h->f24; i++) {
        SrcA *s;
        ElemA *e;
        u32 shift;
        int idx2;
        int c1;
        s = &h->f28[i];
        e = &this->f4[i];
        e->f0 = s->f4;
        e->f4 = s->f8;
        c1 = h->f28[i].f4;
        e->f1c = s->f20;
        if (c1 != -1) {
            u32 v = h->f18[c1].f10;
            shift = (v >> 26) & MAT_TEXFMT_MASK;
            e->f1c |= v;
        }
        idx2 = h->f28[i].f8;
        if (idx2 != -1) {
            u32 v2;
            if (h->f20 == 0)
                OS_Terminate();
            v2 = h->f20[idx2].fc;
            if (shift == MAT_TEXFMT_PLTT4)
                e->f20 = v2 >> 3;
            else
                e->f20 = v2 >> 4;
        }
        e->f24 = s->f24;
        e->f28 = s->f28;
        e->f2c = s->f2c;
        e->f8 = s->fc;
        e->fc = s->f10;
        e->f10 = s->f14;
        e->f14 = s->f18;
        e->f18 = s->f1c;
    }
    this->f8 = (ElemB *)p;
    for (i = 0; i < h->f4; i++) {
        s2 = &h->f8[i];
        e2 = &this->f8[i];
        e2->f18 = 0;
        if (s2->f10 != FX32_ONE)
            e2->f18 |= 1;
        if (s2->f14 != FX32_ONE)
            e2->f18 |= 1;
        if (s2->f18 != FX32_ONE)
            e2->f18 |= 1;
        e2->f18 |= e2[s2->f8].f18;
        e2->fc = s2->f10;
        e2->f10 = s2->f14;
        e2->f14 = s2->f18;
        e2->f1a = s2->f1c << 4;
        e2->f1c = s2->f1e << 4;
        e2->f1e = s2->f20 << 4;
        e2->f20 = s2->f24;
        e2->f24 = s2->f28;
        e2->f28 = s2->f2c;
        e2->f2c = 0;
        e2->f30 = 0;
    }
}

extern "C" int BMD_GetBlendBufferSize(void *p) {
    BMD_File *s = (BMD_File *)p;
    return (int)&((Matrix4x3 *)0)[s->numBones];
}

void Model_SetBlendBuffer(int *p, int v) {
    p[4] = v; // the fifth word (offset 0x10) of the object
}

void ModelComponents::SetMaterialPolygonMode(int mode, int index) {
    BMD_Material *e = &materials[index];
    e->flags &= ~MAT_POLYMODE_MASK;
    e->flags |= mode << 4;
}

void ModelComponents::SetPolygonMode(int mode) {
    int i;
    int count = modelFile->numMaterials;
    for (i = 0; i < count; i++)
        SetMaterialPolygonMode(mode, i);
}

void ModelComponents::SetMaterialAlpha(unsigned int value, int index) {
    BMD_Material *e = &materials[index];
    e->flags &= ~MAT_ALPHA_MASK;
    e->flags |= value << 16;
}

void ModelComponents::SetAlpha(unsigned int alpha) {
    int i;
    int count = modelFile->numMaterials;
    for (i = 0; i < count; i++)
        SetMaterialAlpha(alpha, i);
}

/* The two passes dExtShadowModel_c::RenderAll draws each shadow volume with.
   The mask pass draws back faces as shadow polygons with polygon ID 0, which
   marks the stencil; the draw pass draws front faces as shadow polygons
   with polygonID, which shades what the mask marked. */
void ModelComponents::SetShadowMask(int alpha) {
    int i;
    int n = modelFile->numMaterials;
    for (i = 0; i < n; i++) {
        BMD_Material *e = &materials[i];
        e->flags &= ~(MAT_POLYMODE_MASK | MAT_RENDER_BACK | MAT_RENDER_FRONT | MAT_POLYID_MASK);
        e->flags |= MAT_RENDER_BACK;
        e->flags |= MAT_POLYMODE_SHADOW;
        e->flags &= ~MAT_ALPHA_MASK;
        e->flags |= alpha << 16;
    }
}

void ModelComponents::SetShadowDraw(int alpha, int polygonID) {
    int i;
    int n = modelFile->numMaterials;
    for (i = 0; i < n; i++) {
        BMD_Material *e = &materials[i];
        e->flags &= ~(MAT_POLYMODE_MASK | MAT_RENDER_BACK | MAT_RENDER_FRONT | MAT_POLYID_MASK);
        e->flags |= polygonID << 24;
        e->flags |= MAT_RENDER_FRONT;
        e->flags |= MAT_POLYMODE_SHADOW;
        e->flags &= ~MAT_ALPHA_MASK;
        e->flags |= alpha << 16;
    }
}

void ModelComponents::SetMaterialPolygonID(int id, int index) {
    BMD_Material *e = &materials[index];
    e->flags &= ~MAT_POLYID_MASK;
    e->flags |= id << 24;
}

void ModelComponents::SetPolygonID(int id) {
    int i;
    int count = modelFile->numMaterials;
    for (i = 0; i < count; i++)
        SetMaterialPolygonID(id, i);
}

void ModelComponents::SetMaterialDiffuse(unsigned int color, int index) {
    BMD_Material *e = &materials[index];
    e->diffuseAmbient &= ~MAT_DIFFUSE_MASK;
    e->diffuseAmbient |= color;
}

void ModelComponents::SetDiffuse(unsigned int color) {
    int i;
    int count = modelFile->numMaterials;
    for (i = 0; i < count; i++)
        SetMaterialDiffuse(color, i);
}

void ModelComponents::SetMaterialAmbient(unsigned int color, int index) {
    BMD_Material *e = &materials[index];
    e->diffuseAmbient &= MAT_LOW_HALF_MASK;
    e->diffuseAmbient |= color << 16;
}

void ModelComponents::SetAmbient(unsigned int color) {
    int i;
    int count = modelFile->numMaterials;
    for (i = 0; i < count; i++)
        SetMaterialAmbient(color, i);
}

void ModelComponents::SetMaterialEmission(unsigned int color, int index) {
    BMD_Material *e = &materials[index];
    e->specularEmission &= MAT_LOW_HALF_MASK;
    e->specularEmission |= color << 16;
}

void ModelComponents::SetEmission(unsigned int color) {
    int i;
    int count = modelFile->numMaterials;
    for (i = 0; i < count; i++)
        SetMaterialEmission(color, i);
}

void ModelComponents::SetMaterialTexCoordGen(unsigned int value, int index) {
    struct Element { char pad[MAT_FLAGS_OFFSET]; unsigned int flags; char pad2[MAT_RECORD_SIZE - MAT_FLAGS_OFFSET - sizeof(unsigned int)]; };
    struct Obj { void *pad0; struct Element *arr; };
    struct Obj *obj = (struct Obj *)this;
    struct Element *e = &obj->arr[index];
    unsigned int *flags = &e->flags;
    *flags &= ~MAT_TEXGEN_MASK;
    *flags |= value << MAT_TEXGEN_SHIFT;
}

extern "C" void ModelComponents_SetBoneAnimation(int obj, int i, BCA_File *a, short b) {
    ModelBone *e = &((ModelComponents *)obj)->bones[i];
    e->anim = a;
    e->animFrame = b;
}

void InitialiseRenderState(void) {
    OS_EnableDTCM();
    G3X_AlphaTest(true, 0);
    G3X_AlphaBlend(true);
    G3X_SetClearColor(0, 0, GX_RGB(31, 31, 31), 0, false);
    if (GX_GetBankForTex() == 0) {
        OS_Terminate();
    }
    if (GX_GetBankForTexPltt() != 0) {
        return;
    }
    OS_Terminate();
}

extern "C" void InitialiseVramGlobals(void) {
    int r = GX_GetSizeOfTex();
    sVramTexSize = 0;
    sVramTex4x4TexelDataStart = 0;
    sVramTex4x4IndexDataStart = 0x20000;
    sVramTex4x4TexelDataEnd = 0x20000;
    sVramTexEnd = r;
    sVramPalEnd = GX_GetSizeOfTexPltt();
    sVramPalStart = 0;
}

extern "C" int Vram_GetTex4x4TexelDataStart(void) {
    return sVramTex4x4TexelDataStart;
}

int Vram_GetTexEnd(void) {
    return sVramTexEnd;
}

extern "C" int Vram_GetPaletteStart(void) {
    return sVramPalStart;
}

extern "C" int Vram_GetPaletteEnd(void) {
    return sVramPalEnd;
}

u32 dExtSimpleModel_c::GetVramOffset(u32 size) {
    u32 *p;
    u32 b = sVramTex4x4TexelDataEnd - sVramTex4x4TexelDataStart;
    u32 a = sVramTexEnd - sVramTex4x4IndexDataStart;
    if ((a << 1) > b && a > size) {
        p = &sVramTexEnd;
    } else if (b > size) {
        p = &sVramTex4x4TexelDataEnd;
    } else {
        OS_Terminate();
    }
    *p -= size;
    return *p;
}

u32 dExtSimpleModel_c::LoadTextureToVram(char *texData, u32 size) {
    u32 vramOffset = GetVramOffset(size);
    GX_BeginLoadTex();
    GX_LoadTex(texData, vramOffset, size);
    sVramTexSize += size;
    GX_EndLoadTex();
    return vramOffset;
}

u32 dExtSimpleModel_c::LoadCompressedTextureToVram(char *src, u32 size, char *dst) {
    u32 vramOffset;

    if ((sVramTex4x4TexelDataEnd - sVramTex4x4TexelDataStart) < size)
        OS_Terminate();
    GX_BeginLoadTex();
    GX_LoadTex(src, sVramTex4x4TexelDataStart, size);
    sVramTexSize += size;
    GX_LoadTex(dst, sVramTex4x4IndexDataStart, size / 2);
    sVramTexSize += size >> 1;
    GX_EndLoadTex();
    vramOffset = sVramTex4x4TexelDataStart;
    sVramTex4x4TexelDataStart += size;
    sVramTex4x4IndexDataStart += size >> 1;
    return vramOffset;
}

u32 Vram_AllocPalette(const void *src, u32 size) {
    u32 slot;
    u32 end;

    slot = sVramPalStart;
    end = sVramPalEnd;

    if (slot + size > end)
        OS_Terminate();

    GX_BeginLoadTexPltt();
    GX_LoadTexPltt(src, sVramPalStart, size);
    GX_EndLoadTexPltt();

    slot = sVramPalStart;
    sVramPalStart = slot + ((size + MAT_PAL_ROUND_16) & MAT_PAL_MASK_16);

    return slot;
}

u32 Vram_AllocPaletteFromEnd(const void *src, u32 size) {
    u32 slot;
    u32 end;

    slot = sVramPalStart;
    end = sVramPalEnd;

    if (slot + size > end)
        OS_Terminate();

    sVramPalEnd -= (size + MAT_PAL_ROUND_16) & MAT_PAL_MASK_16;

    GX_BeginLoadTexPltt();
    GX_LoadTexPltt(src, sVramPalEnd, size);
    GX_EndLoadTexPltt();

    return sVramPalEnd;
}

void dExtSimpleModel_c::LoadTexAndPal(BMD_File &file) {
    u32 i;
    u32 ret;
    u32 sz;
    BMD_Palette *p;
    BMD_Texture *t;

    for (i = 0; i < file.numTextures; i++) {
        t = &file.textures[i];
        sz = t->size;
        if (((t->flags >> MAT_TEXFMT_SHIFT) & MAT_TEXFMT_MASK) == MAT_TEXFMT_COMP4X4) {
            ret = LoadCompressedTextureToVram(t->data, sz, t->data + sz);
        } else {
            ret = LoadTextureToVram(t->data, sz);
        }
        t->flags = (t->flags & ~MAT_LOW_HALF_MASK) | ((ret >> 3) & MAT_LOW_HALF_MASK);
    }

    GX_BeginLoadTexPltt();

    for (i = 0; i < file.numPalettes; i++) {
        p = &file.palettes[i];
        sz = p->size;
        if (sVramPalStart + sz > sVramPalEnd)
            OS_Terminate();
        if (sz <= MAT_PAL_SMALL_MAX) {
            GX_LoadTexPltt(p->data, sVramPalStart, sz);
            p->vramOffset = sVramPalStart;
            sVramPalStart = sVramPalStart + ((sz + MAT_PAL_ROUND_8) & MAT_PAL_MASK_8);
        } else {
            sVramPalEnd = sVramPalEnd - ((sz + MAT_PAL_ROUND_16) & MAT_PAL_MASK_16);
            GX_LoadTexPltt(p->data, sVramPalEnd, sz);
            p->vramOffset = sVramPalEnd;
        }
    }

    GX_EndLoadTexPltt();
}
