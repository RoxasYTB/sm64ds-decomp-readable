#include "game/scene/versus_entry_scene.h"
#include "game/scene/versus_entry_mesh.h"
#include "engine/model/model_file.h"
#include "engine/model/model_simple.h"
#include "engine/file/shared_file_ref.h"
#include "engine/heap/memory_api.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_types.h"
#include "nitro/gx/gx_3d_immediate.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"

#define ENTRY_RIPPLE_FRAMES 100
#define ENTRY_GRID_DIM      20
#define ENTRY_MAT_TEX_FMT(p)    (((p) >> 0x1a) & 7)
#define ENTRY_MAT_TEX_SIZE_S(p) (((p) >> 0x14) & 7)
#define ENTRY_MAT_TEX_SIZE_T(p) (((p) >> 0x17) & 7)
#define ENTRY_MESH_POLYGON_ATTR 0x11f0088
#define ENTRY_SMALL_PALETTE_BYTES 8
#define ENTRY_TOUCH_SCALE_SHIFT 3
#define ENTRY_NORMAL_AXIS(c)    ((c) >> 3 & 0x3ff)
#define ENTRY_RIPPLE_SPEED      0x18444
#define ENTRY_RIPPLE_AMPLITUDE  0x3a000
#define ENTRY_RIPPLE_DECAY      0x947
#define ENTRY_RIPPLE_WAVELENGTH 364
#define ENTRY_TEX_EXTENT        0x80000
#define ENTRY_MESH_HANDLER_BEHAVIOR 1
#define ENTRY_MESH_HANDLER_RENDER   2

enum EntryMeshFileId {
    FILE_RAINBOW_BMD = 0x8418,
};

#pragma defer_codegen off

void *dScEntry_c_classInit_ENTRY(void) {
    return new dScEntry_c;
}

extern "C" {
void G3_LoadMtx43(void *);
}
unsigned int Vram_AllocPalette(const void *, unsigned int);
unsigned int Vram_AllocPaletteFromEnd(const void *, unsigned int);

extern Matrix4x3 gViewMtx;

extern ModelFileB EntryMeshTextureFile;
extern EntryMeshHandler EntryMeshHandlers[3];

void EntryMesh::SendMaterial() {
    REG_DIF_AMB = mMaterial.difAmb;
    REG_SPE_EMI = mMaterial.speEmi;
    G3_TexImageParam((GXTexFmt)ENTRY_MAT_TEX_FMT(mMaterial.param), GX_TEXGEN_NONE,
                     (GXTexSizeS)ENTRY_MAT_TEX_SIZE_S(mMaterial.param),
                     (GXTexSizeT)ENTRY_MAT_TEX_SIZE_T(mMaterial.param), GX_TEXREPEAT_NONE,
                     GX_TEXFLIP_NONE, (GXTexPlttColor0)((mMaterial.param >> 0x1d) & 1),
                     mMaterial.texAddr);
    G3_TexPlttBase(mMaterial.pltAddr, (GXTexFmt)ENTRY_MAT_TEX_FMT(mMaterial.param));
    REG_POLYGON_ATTR = ENTRY_MESH_POLYGON_ATTR;
}

void EntryMesh::CalcMatrix() {
    Matrix4x3_FromTranslation(&gScratchMtx, (mPos.x - FX32_CONST(250)) >> 3, (mPos.y - FX32_CONST(250)) >> 3,
                              mPos.z >> 3);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngleY);
    mMtx = gScratchMtx;
    MTX_Inverse43(&gScratchMtx, &gScratchMtx);
    mInvMtx = gScratchMtx;
}

struct BMDMaterialColors {
    char pad_00[0x28];
    int difAmb;
    int speEmi;
};
typedef char BMDMaterialColors_size_must_be_0x30[sizeof(BMDMaterialColors) == 0x30 ? 1 : -1];

int EntryMesh::LoadTexture(BMD_File *file) {
    char *d;
    BMD_Texture *tex;
    BMD_Palette *pal;
    int sz;

    tex = file->textures;
    d = (char *)file->materials;
    pal = file->palettes;

    mMaterial.texAddr =
        dExtSimpleModel_c::LoadCompressedTextureToVram(tex->data, tex->size, tex->data + tex->size);
    sz = pal->size;
    if (sz <= ENTRY_SMALL_PALETTE_BYTES)
        mMaterial.pltAddr = Vram_AllocPalette(pal->data, sz);
    else
        mMaterial.pltAddr = Vram_AllocPaletteFromEnd(pal->data, sz);
    mMaterial.difAmb = ((BMDMaterialColors *)d)->difAmb;
    mMaterial.speEmi = ((BMDMaterialColors *)d)->speEmi;
    mMaterial.param = tex->flags;
    if (mMaterial.texAddr == 0 || mMaterial.pltAddr == 0)
        return 0;
    return 1;
}

void EntryMesh::TouchAt(Vector3 *touch) {
    Vector3 origin;
    Vector3 r;
    Vector3 out;
    origin.x = 0;
    origin.y = FX32_CONST(350);
    origin.z = -FX32_CONST(800);
    Vec3_Sub(&out, &origin, touch);
    Vec3_Asr(&r, &out, ENTRY_TOUCH_SCALE_SHIFT);
    r.x = r.x + FX32_CONST(250);
    r.y = r.y + FX32_CONST(250);
    StartRipple(r.x, r.y);
}

void EntryMesh::CalcNormals() {
    VecFx32 ej;
    VecFx32 ei;
    VecFx32 n;
    EntryMeshVertex *p;
    int i;
    int j;

    p = mVertices;

    for (i = 0; i < mGridDim[1]; i++) {
        for (j = 0; j < mGridDim[0]; j++) {
            int *q;
            int z = 0;
            q = (int *)&ej;
            q[0] = z;
            q[1] = z;
            q[2] = z;
            q = (int *)&ei;
            q[0] = z;
            q[1] = z;
            q[2] = z;
            q = (int *)&n;
            q[0] = z;
            q[1] = z;
            q[2] = z;

            if (j == 0)
                VEC_Subtract(&p->pos, &(p + 1)->pos, &ej);
            else if (j == mGridDim[0] - 1)
                VEC_Subtract(&(p - 1)->pos, &p->pos, &ej);
            else
                VEC_Subtract(&(p - 1)->pos, &(p + 1)->pos, &ej);

            if (i == 0)
                VEC_Subtract(&p->pos, &(p + mGridDim[1])->pos, &ei);
            else if (i == mGridDim[1] - 1)
                VEC_Subtract(&(p - mGridDim[1])->pos, &p->pos, &ei);
            else
                VEC_Subtract(&(p - mGridDim[1])->pos, &(p + mGridDim[1])->pos, &ei);

            VEC_CrossProduct(&ej, &ei, &n);
            n.z >>= 1;
            VEC_Normalize(&n, &n);
            p->normal =
                ENTRY_NORMAL_AXIS(n.x) | (ENTRY_NORMAL_AXIS(n.y) << 10) | (ENTRY_NORMAL_AXIS(n.z) << 20);
            p++;
        }
    }
}

void EntryMesh::PinBorder() {
    int i;
    for (i = 0; i < mNumVertices; i++) {
        EntryMeshVertex *v = &mVertices[i];
        if (v->pos.x == 0 || v->pos.x == FX32_CONST(500) || v->pos.y == 0 || v->pos.y == FX32_CONST(500))
            v->pos.z = 0;
    }
}

int EntryMesh::RippleHeight(int dist) {
    int cnt = mRippleTimer;
    int amp, slope, decay, envelope, idx, sine;
    short phase;
    if (cnt == 0)
        return 0;
    if (dist > (ENTRY_RIPPLE_FRAMES - cnt) * ENTRY_RIPPLE_SPEED)
        return 0;
    phase = RipplePhase(dist);
    amp = RippleAmplitude(ENTRY_RIPPLE_FRAMES - mRippleTimer);
    slope = FX_Div(amp, FX32_CONST(900));
    decay = FX_MUL((-slope), dist);
    envelope = amp + decay;
    if (envelope < 0)
        envelope = 0;
    idx = (unsigned short)phase >> 4;
    sine = FX_SinCosTable_[idx * 2];
    return FX_MUL(sine, envelope);
}

int EntryMesh::RippleAmplitude(int age) {
    return ENTRY_RIPPLE_AMPLITUDE - age * ENTRY_RIPPLE_DECAY;
}

short EntryMesh::RipplePhase(int dist) {
    int t = FX_Div(DEG(360) - 1, FX32_CONST(ENTRY_RIPPLE_WAVELENGTH));
    int v = FX_MUL(dist, t);
    return (v - mRipplePhase);
}

void EntryMesh::CalcDistances() {
    int i;
    for (i = 0; i < mNumVertices; i++) {
        EntryMeshVertex *v = &mVertices[i];
        VecFx32 flat = v->pos;
        flat.z = 0;
        v->dist = Vec3_Dist(&mRippleCenter, &flat);
    }
}

void EntryMesh::StartRipple(int x, int y) {
    mRippleCenter.x = x;
    mRippleCenter.y = y;
    mRippleCenter.z = 0;
    CalcDistances();
    mRippleTimer = ENTRY_RIPPLE_FRAMES;
}

void EntryMesh::DrawGrid() {
    Matrix4x3 mtx;
    int i, j;

    G3_PushMtx();
    MTX_Concat43(&mMtx, &gViewMtx, &mtx);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_LoadMtx43(&mtx);
    G3_MtxMode(GX_MTXMODE_POSITION);
    G3_LoadMtx43(&mtx);
    G3_LightVector(GX_LIGHTID_3, 0, 0, -FX16_CONST(1.0));
    G3_LightColor(GX_LIGHTID_3, GX_RGB(31, 31, 31));
    SendMaterial();

    G3_Scale(FX32_CONST(16), FX32_CONST(16), FX32_CONST(16));

    for (i = 0; i < mGridDim[0] - 1; i++) {
        G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
        for (j = 0; j < mGridDim[1]; j++) {
            EntryMeshVertex *p0 = &mVertices[i + j * mGridDim[1]];
            EntryMeshVertex *p1 = &mVertices[i + 1 + j * mGridDim[1]];

            REG_TEXCOORD = p0->texCoord;
            REG_NORMAL = p0->normal;
            G3_Vtx(p0->pos.x >> 7, p0->pos.y >> 7, p0->pos.z >> 7);
            REG_TEXCOORD = p1->texCoord;
            REG_NORMAL = p1->normal;
            G3_Vtx(p1->pos.x >> 7, p1->pos.y >> 7, p1->pos.z >> 7);
        }
        G3_End();
    }
    G3_PopMtx(1);
}

void EntryMesh::UpdateRipple() {
    int i;
    if (DecIfAbove0_Short(&mRippleTimer) == 0)
        return;
    for (i = 0; i < mNumVertices; i++) {
        EntryMeshVertex *v = &mVertices[i];
        v->pos.z = RippleHeight(v->dist);
    }
    CalcNormals();
    PinBorder();
    mRipplePhase = mRipplePhase + DEG(24);
}

void EntryMesh::InitGrid() {
    int x = 0;
    int y = 0;
    int row, col;

    for (row = 0; row < mGridDim[1]; row++) {
        for (col = 0; col < mGridDim[0]; col++) {
            EntryMeshVertex *v = &mVertices[row * mGridDim[1] + col];
            v->pos.x = x;
            v->pos.y = y;
            v->pos.z = 0;
            v->normal = GX_VECFX10(0, 0, FX32_ONE - 1);
            int du = ENTRY_TEX_EXTENT / (mGridDim[0] - 1);
            int dv = ENTRY_TEX_EXTENT / (mGridDim[1] - 1);
            int s = du * col;
            int t = ENTRY_TEX_EXTENT - dv * row;
            v->texCoord = GX_ST(s, t);
            if (col == mGridDim[0] - 2)
                x = FX32_CONST(500);
            else
                x += FX32_CONST(500) / (mGridDim[0] - 1);
        }
        x = 0;
        if (row == mGridDim[1] - 2)
            y = FX32_CONST(500);
        else
            y += FX32_CONST(500) / (mGridDim[1] - 1);
    }
}

int EntryMesh::Destroy() {
    ::operator delete[](mVertices);
    return 1;
}

int EntryMesh::Render() {
    (this->*mState[ENTRY_MESH_HANDLER_RENDER])();
    return 1;
}

int EntryMesh::Behavior() {
    (this->*mState[ENTRY_MESH_HANDLER_BEHAVIOR])();
    return 1;
}

int EntryMesh::Init(const Vector3 *pos, int angleY) {
    mGridDim[0] = ENTRY_GRID_DIM;
    mGridDim[1] = ENTRY_GRID_DIM;
    mNumVertices = mGridDim[0] * mGridDim[1];
    mVertices = (EntryMeshVertex *)::operator new[](mNumVertices * sizeof(EntryMeshVertex));
    LoadTexture((BMD_File *)EntryMeshTextureFile.LoadBmdRebased());
    EntryMeshTextureFile.Release();
    mState = EntryMeshHandlers;
    (this->*(*mState))();
    mPos.x = pos->x;
    mPos.y = pos->y;
    mPos.z = pos->z;
    mAngleX = 0;
    mAngleY = angleY;
    mAngleZ = 0;
    CalcMatrix();
    return 1;
}

ModelFileB EntryMeshTextureFile(FILE_RAINBOW_BMD);

extern "C" EntryMeshHandler EntryMeshHandlers[3] = {
    &EntryMesh::InitGrid,
    &EntryMesh::UpdateRipple,
    &EntryMesh::DrawGrid,
};

extern "C" {
u32 sEntryEntryBssTail[5];
}
