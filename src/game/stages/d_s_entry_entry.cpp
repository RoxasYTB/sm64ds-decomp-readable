//cpp
#include "dScEntry_c.h"
#include "private/ov075_entry_mesh.h"
#include "BMD_File.h"
#include "dExtSimpleModel_c.h"
#include "SharedFilePtr.h"
#include "Memory.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "nitro/fx/fx.h"
#include "nitro/gx/g3imm.h"
#include "nitro/hw/registers.h"
#include "nitro/gx/g3imm_cmd.h"
#include "nitro/gx/g3imm_light.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_trig.h"

#define ENTRY_RIPPLE_FRAMES 100
#define ENTRY_GRID_DIM      20 /* vertices per side */
/* The BMD material word: texture format (bits 26-28), S size (20-22), T size (23-25). */
#define ENTRY_MAT_TEX_FMT(p)    (((p) >> 0x1a) & 7)
#define ENTRY_MAT_TEX_SIZE_S(p) (((p) >> 0x14) & 7)
#define ENTRY_MAT_TEX_SIZE_T(p) (((p) >> 0x17) & 7)
#define ENTRY_MESH_POLYGON_ATTR 0x11f0088 /* polygon id 1, alpha 31, front faces only, light 3 */
#define ENTRY_SMALL_PALETTE_BYTES 8 /* up to this size a palette is allocated from the start of the VRAM, larger ones from the end */
#define ENTRY_TOUCH_SCALE_SHIFT 3 /* the touch offset is shrunk to 1/8 */
#define ENTRY_NORMAL_AXIS(c)    ((c) >> 3 & 0x3ff) /* 1.12 fixed to the 10-bit signed field of a packed normal */
#define ENTRY_RIPPLE_SPEED      0x18444 /* the front advances this far per frame, about 24.27 units */
#define ENTRY_RIPPLE_AMPLITUDE  0x3a000 /* 58 units at the start, then ... */
#define ENTRY_RIPPLE_DECAY      0x947 /* ... this much less each frame */
#define ENTRY_RIPPLE_WAVELENGTH 364
#define ENTRY_TEX_EXTENT        0x80000 /* the texture's s and t range: 128 texels in 20.12 */
/* The rows of mState after InitGrid's: UpdateRipple, DrawGrid. */
#define ENTRY_MESH_HANDLER_BEHAVIOR 1
#define ENTRY_MESH_HANDLER_RENDER   2

/* The archive files this unit loads, named after their ROM file names. An id
 * is the archive (ar0 0x8000, en1 0x8400, c2d 0x9800, ar1 0x9c00, then one archive per
 * language from 0xa000: English, French, German, Italian, Spanish) plus the
 * file index inside it. */
enum EntryMeshFileId {
    FILE_RAINBOW_BMD = 0x8418,
};

/* ROM order: the ENTRY factory, then EntryMesh. */
#pragma defer_codegen off

/* The ENTRY profile's factory. */
void *dScEntry_c_classInit_ENTRY(void) {
    return new dScEntry_c;
}

/* EntryMesh: the entry-menu grid mesh dEntObj_c keeps at +0xe80
 * (include/private/ov075_entry_mesh.h). dEntObj_c::Init calls Init,
 * its Behavior and Render call Behavior and Render, which run the
 * {init, behavior, render} handler row this file's static initializer builds:
 * InitGrid, UpdateRipple and DrawGrid. */

extern "C" {
/* local extern: the geometry-engine matrix load, declared only in
   decl_common.h, which clashes with dScEntry_c.h's vtable spellings. */
void G3_LoadMtx43(void *);
}
/* local extern: the BMD texture and palette VRAM loaders. */
unsigned int Vram_AllocPalette(const void *, unsigned int);
unsigned int Vram_AllocPaletteFromEnd(const void *, unsigned int);
/* local extern: the camera matrix, declared per consumer (d_ext_model.cpp,
   d_ent_obj.cpp). */
extern Matrix4x3 gViewMtx;
/* The mesh texture handle (file 0x8418) and the handler row: the static
   initializer constructs the one and fills the other. */
extern ModelFileB EntryMeshTextureFile;
extern EntryMeshHandler EntryMeshHandlers[3];

/* Push the cached material to the geometry engine: diffuse/ambient,
 * specular/emission, the texture image param and the palette base, then a
 * fixed polygon attribute, through NitroSDK's G3 immediate inlines. Same
 * shape as daPicGate_c::LoadMaterial. */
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

/* Build mMtx from mPos (recentred on the 0xfa000 grid middle, in 1/8
 * units) and mAngleY, and keep its inverse in mInvMtx. */
void EntryMesh::CalcMatrix() {
    Matrix4x3_FromTranslation(&gScratchMtx, (mPos.x - FX32_CONST(250)) >> 3, (mPos.y - FX32_CONST(250)) >> 3,
                              mPos.z >> 3);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngleY);
    mMtx = gScratchMtx;
    MTX_Inverse43(&gScratchMtx, &gScratchMtx);
    mInvMtx = gScratchMtx;
}

/* A BMD_Material's two colour words, which BMD_File.h still keeps inside
 * pad_28 (a shared header with hundreds of consumers): SendMaterial pushes
 * the copies to DIF_AMB and SPE_EMI. Names as in EntryMesh::mMaterial. */
struct BMDMaterialColors {
    char pad_00[0x28];
    int difAmb; /* 0x28 */
    int speEmi; /* 0x2c */
};
typedef char BMDMaterialColors_size_must_be_0x30[sizeof(BMDMaterialColors) == 0x30 ? 1 : -1];

/* Load the mesh's texture and palette from its BMD file into VRAM and keep
 * the addresses with the first material's colours and the texture's
 * parameter word; 0 if either load failed. */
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
    /* d is the first BMD_Material. */
    mMaterial.difAmb = ((BMDMaterialColors *)d)->difAmb;
    mMaterial.speEmi = ((BMDMaterialColors *)d)->speEmi;
    mMaterial.param = tex->flags;
    if (mMaterial.texAddr == 0 || mMaterial.pltAddr == 0)
        return 0;
    return 1;
}

/* Map a touched world point into grid space and start a ripple there. */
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

/* Pack each vertex's normal from the cross product of its row and column
 * neighbour differences (one-sided at the grid edges), z halved. */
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

/* Hold the border vertices (x or y at 0 or the 0x1f4000 far edge) flat. */
void EntryMesh::PinBorder() {
    int i;
    for (i = 0; i < mNumVertices; i++) {
        EntryMeshVertex *v = &mVertices[i];
        if (v->pos.x == 0 || v->pos.x == FX32_CONST(500) || v->pos.y == 0 || v->pos.y == FX32_CONST(500))
            v->pos.z = 0;
    }
}

/* The ripple's height at distance dist from mRippleCenter: a sine of the
 * phase, scaled by an amplitude that decays with the ripple's age and with
 * distance. 0 once the ripple is over or before its front reaches dist. */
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

/* The ripple's amplitude after age frames. */
int EntryMesh::RippleAmplitude(int age) {
    return ENTRY_RIPPLE_AMPLITUDE - age * ENTRY_RIPPLE_DECAY;
}

/* The sine phase at distance dist, behind the advancing mRipplePhase. */
short EntryMesh::RipplePhase(int dist) {
    int t = FX_Div(DEG(360) - 1, FX32_CONST(ENTRY_RIPPLE_WAVELENGTH));
    int v = FX_MUL(dist, t);
    return (v - mRipplePhase);
}

/* Store each vertex's flat (z = 0) distance from mRippleCenter. flat is
   copy-initialized from the POD VecFx32, which mwcc block-moves (ldm/stm);
   assigning it after the declaration copies the three words one by one.
   A Vector3 flat built from v->pos grows this function 0x78 -> 0x88, and
   mRippleCenter stays VecFx32 for the reason the header gives (re-measured
   #821 r111: a Vector3 mRippleCenter makes dEntObj_c's object emit an
   EntryMesh destructor the ROM does not have). */
void EntryMesh::CalcDistances() {
    int i;
    for (i = 0; i < mNumVertices; i++) {
        EntryMeshVertex *v = &mVertices[i];
        VecFx32 flat = v->pos;
        flat.z = 0;
        v->dist = Vec3_Dist(&mRippleCenter, &flat);
    }
}

/* Start a 100-frame ripple at grid point (x, y). */
void EntryMesh::StartRipple(int x, int y) {
    mRippleCenter.x = x;
    mRippleCenter.y = y;
    mRippleCenter.z = 0;
    CalcDistances();
    mRippleTimer = ENTRY_RIPPLE_FRAMES;
}

/* The render handler. Concatenates mMtx with the camera matrix
 * (gViewMtx) and loads the result as both the directional and the
 * position matrix, shines white light 3 straight down -z, sends the material,
 * then draws the (mGridDim[0] - 1) x mGridDim[1] grid as triangle strips:
 * each inner iteration emits vertex (i, j) and vertex (i + 1, j), its 1.19.12
 * position at >>7. The same draw as daPicGate_c::DrawRippleImage. */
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

/* The behavior handler: while the ripple runs, set every vertex's height,
 * repack the normals, hold the border flat and advance the phase. */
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

/* The init handler: lay the vertices out on a flat 0x1f4000-wide square,
 * the last row and column snapped to the far edge, with texture
 * coordinates across 0..0x80000 (v flipped). */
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
            if (col == mGridDim[0] - 2) // the last cell: snap to the far edge
                x = FX32_CONST(500);
            else
                x += FX32_CONST(500) / (mGridDim[0] - 1);
        }
        x = 0;
        if (row == mGridDim[1] - 2) // the last cell: snap to the far edge
            y = FX32_CONST(500);
        else
            y += FX32_CONST(500) / (mGridDim[1] - 1);
    }
}

/* Free the vertex array. */
int EntryMesh::Destroy() {
    ::operator delete[](mVertices);
    return 1;
}

/* Run the row's render handler (DrawGrid). */
int EntryMesh::Render() {
    (this->*mState[ENTRY_MESH_HANDLER_RENDER])();
    return 1;
}

/* Run the row's behavior handler (UpdateRipple). */
int EntryMesh::Behavior() {
    (this->*mState[ENTRY_MESH_HANDLER_BEHAVIOR])();
    return 1;
}

/* Allocate a 20 x 20 grid, load its texture from the shared mesh file, run
 * the init handler (InitGrid) and place the mesh at pos, turned by angleY. */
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
