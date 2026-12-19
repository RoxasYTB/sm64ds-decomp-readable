#include "engine/animation/bone_anim_file.h"
#include "engine/model/model_base.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/fx/fx_matrix43_internal.h"
#include "engine/math/matrix_stack.h"
#include "nitro/gx/gx_3d_immediate.h"
#include "nitro/gx/gx_3d_immediate_commands.h"

#include "nitro/os/os_cache_ops.h"
#include "nitro/mi/mi_dma_transfer.h"
#include "nitro/gx/gx_3d_util.h"
#include "engine/math/calc.h"

#define MODEL_TEXIMAGE_SIZE_S_SHIFT 20
#define MODEL_TEXIMAGE_SIZE_T_SHIFT 23
#define MODEL_TEXIMAGE_SIZE_MASK    7
#define MODEL_BONE_NONE             0xff
#define MODEL_TEXGEN_MODE_ENV       2
#define MODEL_GX_DMA_CHANNEL        3
#define MODEL_SCALE_SHIFT_BASE      12
#define MODEL_MATERIAL_HIDDEN       0x80000000

struct Sub {
    unsigned char *bytes;
    unsigned short *halfs;
    unsigned short *ranges; 
    Matrix4x3 *blk;
};

struct Node {
    s16 f0; s16 f2; s16 f4; s16 f6;
    s16 f8; s16 fa; s16 fc; s16 fe;
    int f10, f14, f18;
    u16 f1c, f1e, f20; s16 f22;
    int f24, f28, f2c;
    u8 pad_30[0x10];
};

struct Buf8 { s16 v[8]; };
struct MeshPart {
    int count;
    unsigned char *ids;
    u32 dlSize;
    const void *dl;
};
struct MeshEntry {
    int count;
    struct MeshPart* part;
};
struct Matrix3x3_Vecs { struct Vector3 v0, v1, v2; };

struct MaterialState {
    u32 textureId;
    u32 paletteId;
    fx32 texScaleS;
    fx32 texScaleT;
    u16 texRotation;
    u16 pad_12;
    fx32 texTransS;
    fx32 texTransT;
    u32 texImageParam;
    u32 texPlttBase;
    u32 polygonAttr;
    u32 difAmb;
    u32 speEmi;
};

extern "C" {
void Matrix4x3_FromScaleRotationTranslation(Matrix4x3 *out, int sa, int sb, int sc, u16 ax, u16 ay, u16 az, int tx, int ty,
                   int tz);
void Matrix4x3_AddScaledProduct(const Matrix4x3 *m0, const Matrix4x3 *m1, Matrix4x3 *dst, fx32 t);
void Matrix4x3_Blend(const Matrix4x3 *m0, const Matrix4x3 *m1, Matrix4x3 *dst, int t);
}

struct Ctx;
struct Src;
struct Dst;
void BCA_SampleBone(Ctx *a, Src *b, int c, Dst *elem);
extern "C" {
void Matrix3x3_NormalizeRows(void *src, void *dst);
void G3_MultMtx33(void *m);
}

#pragma cplusplus off
VecFx32 sUnitScale = {0x1000, 0x1000, 0x1000};
struct Buf8 sTextureHalfSizes = {{4, 8, 16, 32, 64, 128, 256, 512}};
#pragma cplusplus on
extern int gModelRenderScale;
extern const int sIdentityMatrix4x3[12] = {0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0x1000, 0, 0, 0};
extern void *gModelRenderMatrix;
extern u8 gTexCoordGenMode;
extern s16 gTexGenScaleS;
extern s16 gTexGenScaleT;
extern "C" {
void G3_LoadMtx43(void *m);
void G3_MultMtx43(void *m);
void MTX_Concat33(void *a, void *b, void *dst);
void MTX_Copy33To44_(void *a, void *b);
}

void ModelComponents::SampleBoneTree(BMD_Bone *fileBone, BCA_File *file, int frame) {
    struct Node *node = (struct Node *)fileBone;
    int idx = node->f0;
    ModelBone *bone = &bones[idx];
    BCA_File *anim = file;
    if (bone->anim != 0) {
        anim = bone->anim;
        frame = bone->animFrame;
    }
    BCA_SampleBone((Ctx *)anim, (Src *)&anim->boneTracks[idx], frame, (Dst *)bone);
    bone->scaled |= bone[node->f8].scaled;
    if (node->fa != 0)
        SampleBoneTree(fileBone + node->fa, anim, frame);
    if (node->fc != 0)
        SampleBoneTree(fileBone + node->fc, anim, frame);
}

void ModelComponents::UpdateBones(BCA_File *file, int frame)
{
    SampleBoneTree(modelFile->bones, file, frame);
}

void ModelComponents::BlendBones(int arg) {
    unsigned int i;
    Matrix4x3 *save = transforms;
    Matrix4x3 *blend = blendTransforms;

    transforms = blend;
    UpdateVertsUsingBones();
    transforms = save;

    for (i = 0; i < modelFile->numBones; i++)
        Matrix4x3_Blend(&transforms[i], &blend[i], &transforms[i], arg);
}

void Matrix4x3_FromRotationTranslation(Matrix4x3 *out, int ax, int ay, int az, int tx, int ty, int tz) {
    int a0 = FX_SinIdx(ax >> 4);
    int a1 = FX_CosIdx(ax >> 4);
    int b0 = FX_SinIdx(ay >> 4);
    int b1 = FX_CosIdx(ay >> 4);
    int c0 = FX_SinIdx(az >> 4);
    int c1 = FX_CosIdx(az >> 4);
    int p00 = (int)(((s64)a0 * c0) >> 12);
    int p11 = (int)(((s64)a1 * c1) >> 12);
    int p01 = (int)(((s64)a0 * c1) >> 12);
    int p10 = (int)(((s64)a1 * c0) >> 12);

    out->r.m[0][0] = (int)(((s64)b1 * c1) >> 12);
    out->r.m[0][1] = (int)(((s64)b1 * c0) >> 12);
    out->r.m[0][2] = -b0;
    out->r.m[1][0] = FX_MUL(b0, p01) - p10;
    out->r.m[1][1] = p11 + FX_MUL(b0, p00);
    out->r.m[1][2] = (int)(((s64)b1 * a0) >> 12);
    out->r.m[2][0] = p00 + FX_MUL(b0, p11);
    out->r.m[2][1] = FX_MUL(b0, p10) - p01;
    out->r.m[2][2] = (int)(((s64)b1 * a1) >> 12);
    out->t.x = tx;
    out->t.y = ty;
    out->t.z = tz;
}

void ModelComponents::ComposeBoneTree(BMD_Bone *fileBone) {
    struct Node *n = (struct Node *)fileBone;
    Matrix4x3 m;
    int a = n->f0;
    ModelBone *bone = &bones[a];
    if (bone->scaled == 0) {
        Matrix4x3_FromRotationTranslation(&m, bone->rotX, bone->rotY, bone->rotZ, bone->transX, bone->transY,
                      bone->transZ);
    } else {
        Matrix4x3_FromScaleRotationTranslation(&m, bone->scaleX, bone->scaleY, bone->scaleZ, bone->rotX, bone->rotY,
                      bone->rotZ, bone->transX, bone->transY, bone->transZ);
    }
    MTX_Concat43(&m, &transforms[a + n->f8], &transforms[a]);
    if (n->fa != 0)
        ComposeBoneTree((BMD_Bone *)(n + n->fa));
    if (n->fc != 0)
        ComposeBoneTree((BMD_Bone *)(n + n->fc));
}

void ModelComponents::UpdateVertsUsingBones()
{
    MTX_Identity43_(transforms);
    ComposeBoneTree(modelFile->bones);
}

void BMD_ComposeBindPoseTree(void *g, struct Node *n)
{
    Matrix4x3 m;
    s16 a = n->f0;
    Matrix4x3_FromScaleRotationTranslation(&m, n->f10, n->f14, n->f18, (u16)((unsigned)n->f1c << 4),
                  (u16)((unsigned)n->f1e << 4), (u16)((unsigned)n->f20 << 4), n->f24, n->f28,
                  n->f2c);
    {
        Matrix4x3 *t = ((struct Sub *)((BMD_File *)g)->skin)->blk;
        MTX_Concat43(&m, &t[a + n->f8], &t[a]);
    }
    if (n->fa != 0)
        BMD_ComposeBindPoseTree(g, n + n->fa);
    if (n->fc != 0)
        BMD_ComposeBindPoseTree(g, n + n->fc);
}

void BMD_File::BuildInverseBindMatrices() {
    if (!numWeightedMatrices)
        return;
    Matrix4x3 *matrices = ((struct Sub *)skin)->blk;
    MTX_Identity43_(matrices);
    BMD_ComposeBindPoseTree(this, (struct Node *)bones);
    for (u32 i = 0; i < numBones; i++) {
        Matrix4x3 *mat = &((struct Sub *)skin)->blk[i];
        MTX_Inverse43(mat, mat);
    }
    DC_StoreAll();
}

void ModelComponents_BlendWeightedMatrix(ModelComponents *self, int count, int base, Matrix4x3 *out) {
    int i;
    BMD_File *in = self->modelFile;
    out->r.m[0][0] = 0;
    out->r.m[0][1] = 0;
    out->r.m[0][2] = 0;
    out->r.m[1][0] = 0;
    out->r.m[1][1] = 0;
    out->r.m[1][2] = 0;
    out->r.m[2][0] = 0;
    out->r.m[2][1] = 0;
    out->r.m[2][2] = 0;
    out->t.x = 0;
    out->t.y = 0;
    out->t.z = 0;
    for (i = 0; i < count; i++) {
        struct Sub *sub = (struct Sub *)in->skin;
        int idx = base + i;
        unsigned short lh = sub->halfs[idx];
        unsigned char b = sub->bytes[idx];
        Matrix4x3_AddScaledProduct(&self->transforms[lh], &sub->blk[lh], out, b << 4);
    }
}

void ModelComponents_UpdateWeightedMatrices(ModelComponents *self) {
    unsigned int i;
    Matrix4x3 *dst;
    BMD_File *tbl;
    tbl = self->modelFile;
    dst = &self->transforms[tbl->numBones];
    for (i = 0; i < tbl->numWeightedMatrices; i++) {
        unsigned short *arr = ((struct Sub *)tbl->skin)->ranges;
        ModelComponents_BlendWeightedMatrix(self, arr[2 * i], arr[2 * i + 1], dst);
        dst++;
    }
}

void ModelComponents::BindMaterial(int idx) {
    const MaterialState &mat = ((const MaterialState *)materials)[idx];

    REG_POLYGON_ATTR = mat.polygonAttr;
    REG_DIF_AMB = mat.difAmb;
    REG_SPE_EMI = mat.speEmi;
    reg_G3_TEXPLTT_BASE = mat.texPlttBase;
    u32 texImageParam = mat.texImageParam;
    reg_G3_TEXIMAGE_PARAM = texImageParam;

    gTexCoordGenMode = texImageParam >> 30;
    switch (gTexCoordGenMode) {
    case GX_TEXGEN_TEXCOORD: {
        G3_MtxMode(GX_MTXMODE_TEXTURE);

        u32 textureId = *(volatile const u32 *)&mat.textureId;
        const BMD_Texture &tex = modelFile->textures[textureId];
        s16 sin = FX_SinIdx((u16)(mat.texRotation << 4) >> 4);
        s16 cos = FX_CosIdx((u16)(mat.texRotation << 4) >> 4);
        int sSin = (int)(((s64)mat.texScaleS * sin) >> 12);
        int sCos = (int)(((s64)mat.texScaleS * cos) >> 12);
        int tSin = (int)(((s64)mat.texScaleT * sin) >> 12);
        int tCos = (int)(((s64)mat.texScaleT * cos) >> 12);
        int width = tex.width;
        int height = tex.height;

        Mtx43 mtx;
        mtx.r[0].x = sCos;
        mtx.r[0].y = tSin * -height / width;
        mtx.r[0].z = 0;
        mtx.r[1].x = sSin * width / height;
        mtx.r[1].y = tCos;
        mtx.r[1].z = 0;
        mtx.r[2].x = 0;
        mtx.r[2].y = 0;
        mtx.r[2].z = 0;
        mtx.r[3].x = width * (mat.texScaleS - (sSin + sCos)) * 8 -
                     width * (int)(((s64)mat.texScaleS * mat.texTransS) >> 8);
        mtx.r[3].y = height * (tSin - tCos - mat.texScaleT + FX32_CONST(2)) * 8 +
                     height * (int)(((s64)mat.texScaleT * mat.texTransT) >> 8);
        mtx.r[3].z = 0;
        G3_LoadMtx43(&mtx);
        break;
    }

    case GX_TEXGEN_NORMAL: {
        struct Buf8 halfSizes;
        halfSizes = sTextureHalfSizes;
        int sizeS = (texImageParam >> MODEL_TEXIMAGE_SIZE_S_SHIFT) & MODEL_TEXIMAGE_SIZE_MASK;
        int sizeT = (texImageParam >> MODEL_TEXIMAGE_SIZE_T_SHIFT) & MODEL_TEXIMAGE_SIZE_MASK;
        gTexGenScaleS = halfSizes.v[sizeS];
        gTexGenScaleT = -halfSizes.v[sizeT];
        G3_TexCoord(mat.texTransS, mat.texTransT);
        break;
    }
    }
}

struct Part {
    int count;
    unsigned char *cmd;
    u32 dlSize;
    const void *dl;
};
struct Entry {
    int count;
    struct Part* parts;
};

void ModelComponents::DrawDisplayList(int index, const VecFx32 *scale) {
    Matrix3x3 M;
    MtxFx44 N;
    int i;
    struct Part* part;
    struct Entry* e;
    int j;
    int fp_index;
    unsigned char* cmd;
    void* partMtx;
    void* lastMat;

    e = &((struct Entry *)modelFile->displayListGroups)[index];
    part = e->parts;

    for (i = 0; i < e->count; i++, part++) {
        cmd = part->cmd;
        for (j = 0; j < part->count; j++, cmd++) {
            unsigned char b = *cmd;
            int check;
            if (b == MODEL_BONE_NONE)
                continue;

            fp_index = modelFile->transformBoneMap[b];
            partMtx = &transforms[fp_index];

            G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
            G3_Identity();
            G3_MultMtx33(gModelRenderMatrix);

            check = bones[fp_index].scaled;
            if (check) {
                Matrix3x3_NormalizeRows(partMtx, (struct Matrix3x3_Vecs *)&M);
                G3_MultMtx33(&M);
                lastMat = &M;
            } else {
                G3_MultMtx33(partMtx);
                lastMat = partMtx;
            }

            G3_MtxMode(GX_MTXMODE_POSITION);
            G3_LoadMtx43(gModelRenderMatrix);
            if (scale)
                G3_Scale(scale->x, scale->y, scale->z);
            G3_MultMtx43(partMtx);
            G3_Scale(gModelRenderScale, gModelRenderScale, gModelRenderScale);
            G3_StoreMtx(j);
        }

        if (gTexCoordGenMode == MODEL_TEXGEN_MODE_ENV) {
            int sx;
            int sy;
            MTX_Concat33(lastMat, gModelRenderMatrix, &M);
            MTX_Copy33To44_(&M, &N);
            sx = gTexGenScaleS;
            N.m[0][0] = M.m[0][0] * sx;
            N.m[1][0] = M.m[1][0] * sx;
            N.m[2][0] = M.m[2][0] * sx;
            sy = gTexGenScaleT;
            N.m[0][1] = M.m[0][1] * sy;
            N.m[1][1] = M.m[1][1] * sy;
            N.m[2][1] = M.m[2][1] * sy;
            G3_LoadTexMtxEnv(&N.m[0][0]);
            G3_StoreMtx(0);
        }

        MI_SendGXCommand(MODEL_GX_DMA_CHANNEL, part->dl, part->dlSize);
    }
}

void ModelComponents::DrawBillboardDisplayList(int index, Matrix4x3 *mtx, const VecFx32 *scale) {
    int i;
    struct MeshEntry* e;
    const VecFx32 *dir;
    struct MeshPart* part;
    int j;
    Mtx43* mp;
    struct MeshEntry* base;
    int cnt;

    VecFx32 dirv = sUnitScale;
    dir = &dirv;
    if (scale)
        dir = scale;
    i = 0;
    base = (struct MeshEntry *)modelFile->displayListGroups;
    cnt = base[index].count;
    e = base + index;
    if (cnt <= 0)
        return;

    do {
        part = e->part;
        j = 0;
        if (part->count > 0) {
            do {
                Mtx43 mw;
                Mtx43 m;
                int out[9];
                int t;
                int ix;
                ix = part->ids[j];
                ix = modelFile->transformBoneMap[ix];
                mp = (Mtx43 *)&transforms[ix];
                if (mtx) {
                    MTX_Scale43_((Matrix4x3 *)&mw, dir->x, dir->y, dir->z);
                    MTX_Concat43((const Matrix4x3 *)&mw, mtx, (Matrix4x3 *)&mw);
                    MTX_Concat43((const Matrix4x3 *)mp, (const Matrix4x3 *)&mw, (Matrix4x3 *)&mw);
                    mp = &mw;
                }
                m.r[2].y = m.r[2].x = 0;
                m.r[2].z = dir->z;
                m.r[3].x = mp->r[3].x;
                m.r[3].y = mp->r[3].y;
                m.r[3].z = mp->r[3].z;
                if (mtx) {
                    MTX_Concat43(&transforms[ix], mtx, (Matrix4x3 *)&mw);
                    mp = &mw;
                }
                if (mp->r[1].x * mp->r[1].x + mp->r[1].y * mp->r[1].y > FX32_CONST(4)) {
                    m.r[1].x = mp->r[1].x;
                    m.r[1].y = mp->r[1].y;
                    m.r[1].z = 0;
                    VEC_Normalize(&m.r[1], &m.r[1]);
                    t = FX_MUL(m.r[1].x, dir->x);
                    m.r[1].x = t;
                    {
                        int dy = dir->y;
                        int ry = m.r[1].y;
                        m.r[0].y = -t;
                        t = FX_MUL(ry, dy);
                    }
                    m.r[1].y = t;
                    m.r[0].x = t;
                    m.r[0].z = 0;
                } else {
                    m.r[0].x = mp->r[0].x;
                    m.r[0].y = mp->r[0].y;
                    m.r[0].z = 0;
                    VEC_Normalize(&m.r[0], &m.r[0]);
                    m.r[0].x = FX_MUL(m.r[0].x, dir->x);
                    t = FX_MUL(m.r[0].y, dir->y);
                    m.r[1].y = m.r[0].x;
                    m.r[1].x = -t;
                    m.r[0].y = t;
                    m.r[1].z = 0;
                }
                Matrix3x3_NormalizeRows(&m, out);
                G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
                G3_Identity();
                G3_MultMtx33(out);
                G3_MtxMode(GX_MTXMODE_POSITION);
                G3_LoadMtx43(&m);
                {
                    fx32 v = 1 << (modelFile->scaleShift + MODEL_SCALE_SHIFT_BASE);
                    G3_Scale(v, v, v);
                }
                G3_StoreMtx(j);
                j++;
            } while (j < part->count);
        }
        MI_SendGXCommandAsync(MODEL_GX_DMA_CHANNEL, part->dl, part->dlSize, 0, 0);
        MI_WaitDma(MODEL_GX_DMA_CHANNEL);
        i = i + 1;
        cnt = e->count;
    } while (i < cnt);
}

void ModelComponents::Render(Matrix4x3 *mat, const VecFx32 *vec) {
    gModelRenderScale = 1u << (modelFile->scaleShift + MODEL_SCALE_SHIFT_BASE);
    if (!mat) {
        gModelRenderMatrix = (void *)sIdentityMatrix4x3;
    } else {
        gModelRenderMatrix = mat;
    }

    u32 i = 0;
    BMD_Bone *node = modelFile->bones;
    if (i < modelFile->numBones) {
        do {
            if (node->flags & 1) {
                for (int j = 0; j < node->numMaterials; j++) {
                    u8 idx = node->materialIds[j];
                    u32 hidden = ((materials[idx].flags >> 31)) & 1;
                    if (!hidden) {
                        BindMaterial(idx);
                        DrawBillboardDisplayList(node->displayListIds[j], mat, vec);
                    }
                }
            } else {
                for (int j = 0; j < node->numMaterials; j++) {
                    u8 idx = node->materialIds[j];
                    if (!(materials[idx].flags & MODEL_MATERIAL_HIDDEN)) {
                        BindMaterial(idx);
                        DrawDisplayList(node->displayListIds[j], vec);
                    }
                }
            }
            i++;
            node++;
        } while (i < modelFile->numBones);
    }
}

u8 gActorInfoTable[0x90];
