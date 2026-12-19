//cpp
/* ov080/daPicGate_c -- picture-gate helpers: the mesh machinery under the
 * promoted TU (src/game/actors/d_a_pic_gate_methods.cpp).
 * This file holds the destructor pair, then the seventeen
 * helpers that fill the range up to the class TU.
 *
 *   ~daPicGate_c         D1 daPicGate_c, D0 daPicGate_c -- the key function, so
 *                        the vtable and typeinfo come out of this file too.
 *   LoadMaterial         texture/palette/light GX ports from the material
 *                        record kept in mTexRecord; states 2/3 (and a
 *                        stopped wave) force ambient white.
 *   BuildGateMatrix      mMtx from position, rotation and the param1 width,
 *                        and mInvMtx as its inverse.
 *   LoadTexture          decompress this picture's texture record to VRAM.
 *                        `this` is unused: it was a method already.
 *   HitTest              map the closest player's current and previous
 *                        position into gate space; inside the mesh begins a
 *                        wave, beyond the far edge begins one and plays a
 *                        sound.
 *   BuildNormals         per-cell normal from the neighbour cross product,
 *                        packed for G3_NORMAL.
 *   FlattenFrame         cells on the border of the current width/height get
 *                        z = 0 and the flat packed normal.
 *   RippleHeight         wave height at a cell's distance.
 *   WaveAmplitude / WavePhase -- wave-clock math on mWaveParams.
 *   UpdateCellDistances  distance of every cell from the wave origin.
 *   BeginWave            store the origin, refresh cell dists, pick the
 *                        WaveParams row, reload mWaveTimer.
 *   PlaceCornersMirrored / PlaceCorners -- mCorners defaults for the flat
 *                        quad states; the texCoord pattern differs.
 *   DrawFlat             emit the flat quad.
 *   UpdateFlat           the empty state slot.
 *   DrawRippleEnvMapped  the environment-mapped wave-mesh renderer: one
 *                        triangle strip per pair of adjacent cell columns.
 *
 * deslop leftovers:
 * - BuildNormals keeps the triple-store zero-init of its Vec3 locals.
 */

#include "daPicGate_c.h"
#include "common.h"
#include "daPly_c.h"
#include "dExtSimpleModel_c.h"
#include "SharedFilePtr.h"
#include "private/Ov080Mat.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/gx/g3_util.h"
#include "nitro/gx/g3imm.h"
#include "nitro/gx/g3imm_cmd.h"
#include "nitro/gx/g3imm_light.h"
#include "nitro/hw/registers.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "nitro/fx/fx_cp.h"
#include "sound_data.h"


/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define PIC_GATE_LOAD_MATERIAL_WAVE_TIMER_FRAMES_LIMIT 0

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define PIC_GATE_POS_SHIFT 3
/* POLYGON_ATTR words: front faces drawn (0x80), light 3 (0x8); the flat gate is polygon ID 1, alpha 31. */
#define PIC_GATE_POLYGON_ATTR_FLAT 0x11f0088
#define PIC_GATE_POLYGON_ATTR_RIPPLE 0x01000088 /* the rippling gate adds its alpha in bits 16..20 */
#define PIC_GATE_ALPHA_OPAQUE 0x1f
#define PIC_GATE_ALPHA_TRANSLUCENT 0x14 /* alpha 20 of 31 for kind 7 */
#define PIC_GATE_KIND_TRANSLUCENT 7     /* param1 kind drawn translucent; its wave uses its own row */
#define PIC_GATE_KIND_OWN_WAVE 4         /* param1 kind whose wave uses its own row */
#define PIC_GATE_WAVE_ROW_KIND_A 12     /* sWaveParamsByShape row of kind 4 (continuous state) */
#define PIC_GATE_WAVE_ROW_KIND_B 13     /* ... and of kind 7 */
#define PIC_GATE_NUM_FRONT_WAVE_ROWS 6  /* rows 0..5 are the front's, the back's wave rows follow */
#define PIC_GATE_TEXTURE_RECORD_SIZE 0x18 /* bytes per sPictureTextureRecords / sPictureTextureLoaded entry */
#define PIC_GATE_SMALL_PALETTE_SIZE 8   /* palettes of up to this size are allocated from the start of palette VRAM, larger ones from the end */
#define PIC_GATE_NORMAL_COMPONENT_MASK 0x3ff /* one 10-bit component of a packed normal */
#define PIC_GATE_NORMAL_FLAT_PACKED 0x1ff00000 /* packed normal with only z = +0x1ff */
#define PIC_GATE_PHASE_CYCLE 0xffff     /* a full wave phase (one 16-bit turn) */
#define PIC_GATE_NUM_CORNERS 4          /* the gate quad's corners */

#pragma defer_codegen off

/* Locals take the type of the call that fills them: the CalcLib Vec3_* helpers
   write Vector3, the NitroSDK VEC_* and MTX_MultVec43 write VecFx32. The VEC_*
   calls take VecFx32 directly (nitro/fx/fx_vec.h, through math/CalcLib.h).
   MTX_MultVec43 takes VecFx32 with the SDK's MtxFx43, or Vector3 with the
   game's Matrix4x3 through math/MtxStack.h's overload (#5207). HitTest's
   calls use the game's matrix stack, so their outputs are Vector3. */

extern "C" void G3_LoadMtx43(void *m);
void PlayBank3SoundAtPosition(u32 id, const Vector3 *pos);
u32   Vram_AllocPalette(const void *src, u32 size);
unsigned int Vram_AllocPaletteFromEnd(const void *src, unsigned int size);

extern Matrix4x3 gViewMtx;
extern const daPicGate_c::WaveParams sWaveParamsByShape[7];
extern SharedFilePtr *const sPictureModelFiles[19];
extern unsigned char sPictureTextureRecords[];
extern unsigned char sPictureTextureLoaded[];

/* Members in reverse, then ~dActor_c. Written first: with codegen not
 * deferred it comes out as D1, D0, D2 in place, the cartridge's order. */
daPicGate_c::~daPicGate_c()
{
}

void daPicGate_c::LoadMaterial() {
    Ov080Mat *mat = (Ov080Mat *)mTexRecord;
    unsigned char mode = (param1 >> PIC_GATE_PARAM_STATE_SHIFT) & PIC_GATE_PARAM_STATE_MASK;
    u32 difAmb = mat->difAmb;
    if (mode >= PIC_GATE_STATE_FIRST_FLAT || mWaveTimer == PIC_GATE_LOAD_MATERIAL_WAVE_TIMER_FRAMES_LIMIT)
        difAmb |= PIC_GATE_AMBIENT_WHITE;
    REG_DIF_AMB = difAmb;
    REG_SPE_EMI = ((Ov080Mat *)mTexRecord)->speEmi;
    {
        Ov080Mat *m2 = (Ov080Mat *)mTexRecord;
        G3_TexImageParam((GXTexFmt)PIC_GATE_TEX_FORMAT(m2->param), GX_TEXGEN_NONE,
                         (GXTexSizeS)PIC_GATE_TEX_SIZE_S(m2->param), (GXTexSizeT)PIC_GATE_TEX_SIZE_T(m2->param),
                         GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE,
                         (GXTexPlttColor0)((m2->param >> 29) & 1), m2->texAddr);
    }
    {
        Ov080Mat *m3 = (Ov080Mat *)mTexRecord;
        G3_TexPlttBase(m3->pltAddr, (GXTexFmt)PIC_GATE_TEX_FORMAT(m3->param));
    }
    REG_POLYGON_ATTR = PIC_GATE_POLYGON_ATTR_FLAT;
}

/* mMtx = translate(pos) * rotate(mAngle) * translate(-width/2): the gate's
 * mesh sits centred on its position, and mInvMtx maps back into it. */
void daPicGate_c::BuildGateMatrix() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, PIC_GATE_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    Matrix4x3_ApplyInPlaceToTranslation(
        &gScratchMtx, -(((unsigned char)(param1 & PIC_GATE_PARAM_WIDTH_MASK) + 1) * PIC_GATE_CELL_SIZE) / 2 >> 3, 0, 0);
    mMtx = gScratchMtx;
    MTX_Inverse43(&gScratchMtx, &gScratchMtx);
    mInvMtx = gScratchMtx;
}

/* LoadTexture: one 0x18-byte record per picture id, decompressed to VRAM on
 * first use (the parallel sPictureTextureLoaded table is the loaded flag).
 * The record keeps the texture port address, the palette port address and
 * the packed parameter word LoadMaterial pushes. */
u8 *daPicGate_c::LoadTexture(s32 i) {
    int off = PIC_GATE_TEXTURE_RECORD_SIZE * i;
    Ov080Mat *e = (Ov080Mat *)&sPictureTextureRecords[off];
    unsigned char *fl = &sPictureTextureLoaded[off];
    if (sPictureTextureLoaded[off] == 0) {
        BMD_Texture *a;
        BMD_Material *b;
        BMD_Palette *c;
        SharedFilePtr *sfp = sPictureModelFiles[i];
        BMD_File *o = (BMD_File *)sfp->LoadBmdRebased();
        a = o->textures;
        b = o->materials;
        c = o->palettes;
        int sz;
        e->texAddr =
            dExtSimpleModel_c::LoadCompressedTextureToVram(a->data, a->size, a->data + a->size);
        sz = c->size;
        if (sz <= PIC_GATE_SMALL_PALETTE_SIZE)
            e->pltAddr = Vram_AllocPalette(c->data, sz);
        else
            e->pltAddr = Vram_AllocPaletteFromEnd(c->data, sz);
        e->difAmb = b->diffuseAmbient;
        e->speEmi = b->specularEmission;
        e->param = a->flags;
        *fl = 1;
        sfp->Release();
    }
    return (u8 *)e;
}

/* HitTest: the closest player's position and previous position transformed
 * into gate space (mInvMtx). A z-straddle means the player crossed the gate
 * plane this frame: inside the cell bounds starts a wave toward the field,
 * beyond the far edge starts one from the other side and clicks. */
void daPicGate_c::HitTest() {
    Vector3 a;
    Vector3 b;
    Vector3 ob;
    Vector3 oa;
    daPly_c *r5;
    int x, y;
    int lim;
    u32 raw;
    u8 nib;

    r5 = ClosestPlayer();
    if (r5 == 0)
        return;

    Vec3_Asr(&a, &r5->mPrevPos, PIC_GATE_POS_SHIFT);
    Vec3_Asr(&b, &r5->mPos, PIC_GATE_POS_SHIFT);
    gScratchMtx = mInvMtx;
    MTX_MultVec43(&a, &gScratchMtx, &oa);
    MTX_MultVec43(&b, &gScratchMtx, &ob);

    if ((oa.z > 0 && ob.z <= 0) || (oa.z < 0 && ob.z >= 0)) {
        x = ob.x << 3;
        y = ob.y << 3;
        ob.x = x;
        ob.y = y;
        if (x < 0)
            return;
        raw = param1;
        nib = raw & PIC_GATE_PARAM_WIDTH_MASK;
        lim = (nib + 1) * FX32_CONST(100);
        if (x > lim)
            return;
        if (y < 0)
            return;
        nib = (raw >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK;
        lim = (nib + 1) * FX32_CONST(100);
        if (y > lim)
            return;
        BeginWave(x, y, 1);
        return;
    }

    if (oa.z <= FX32_CONST(10))
        return;
    if (ob.z > FX32_CONST(10))
        return;
    if (mWaveTimer != 0)
        return;
    x = ob.x << 3;
    y = ob.y << 3;
    ob.x = x;
    ob.y = y;
    if (x < -FX32_CONST(70))
        return;
    raw = param1;
    nib = raw & PIC_GATE_PARAM_WIDTH_MASK;
    lim = (nib + 1) * FX32_CONST(100) + FX32_CONST(70);
    if (x > lim)
        return;
    if (y < -FX32_CONST(200))
        return;
    nib = (raw >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK;
    lim = (nib + 1) * FX32_CONST(100) + FX32_CONST(200);
    if (y > lim)
        return;
    BeginWave(x, y, 0);
    PlayBank3SoundAtPosition(NCS_SE_PICT_TREMBLE, &mCamSpacePos);
}

/* BuildNormals: each cell's normal is the cross product of its column and
 * row neighbours (edge cells take the one-sided edge), halved in z, then
 * normalized and packed 10 bits per axis into Vertex::normal. */
void daPicGate_c::BuildNormals() {
    VecFx32 ej;
    VecFx32 ei;
    VecFx32 n;
    Vertex *p;
    int i;
    int j;

    p = mCells;

    for (i = 0; i < mRows; i++) {
        for (j = 0; j < mCols; j++) {
            int *q;
            int z = 0;
            q = (int *)&ej; q[0] = z; q[1] = z; q[2] = z;
            q = (int *)&ei; q[0] = z; q[1] = z; q[2] = z;
            q = (int *)&n;  q[0] = z; q[1] = z; q[2] = z;

            if (j == 0)
                VEC_Subtract(&p->pos, &p[1].pos, &ej);
            else if (j == mCols - 1)
                VEC_Subtract(&p[-1].pos, &p->pos, &ej);
            else
                VEC_Subtract(&p[-1].pos, &p[1].pos, &ej);

            if (i == 0)
                VEC_Subtract(&p->pos, &(p + mRows)->pos, &ei);
            else if (i == mRows - 1)
                VEC_Subtract(&(p - mRows)->pos, &p->pos, &ei);
            else
                VEC_Subtract(&(p - mRows)->pos, &(p + mRows)->pos, &ei);

            VEC_CrossProduct(&ej, &ei, &n);
            n.z >>= 1;
            VEC_Normalize(&n, &n);
            p->normal =
                (n.x >> 3 & PIC_GATE_NORMAL_COMPONENT_MASK) | ((n.y >> 3 & PIC_GATE_NORMAL_COMPONENT_MASK) << 10) | ((n.z >> 3 & PIC_GATE_NORMAL_COMPONENT_MASK) << 20);
            p += 1;
        }
    }
}

/* FlattenFrame: every cell on the picture's border (x at 0 or the full
 * width, y at 0 or the full height) is reset to z = 0 and the flat packed
 * normal; interior cells are left as they are. */
void daPicGate_c::FlattenFrame() {
    for (int i = 0; i < mNumCells; i++) {
        Vertex *e = mCells + i;
        if (e->pos.x == 0 || e->pos.x == ((unsigned char)(param1 & PIC_GATE_PARAM_WIDTH_MASK) + 1) * FX32_CONST(100) ||
            e->pos.y == 0 || e->pos.y == ((unsigned char)((param1 >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK) + 1) * PIC_GATE_CELL_SIZE) {
            e->pos.z = 0;
            mCells[i].normal = PIC_GATE_NORMAL_FLAT_PACKED;
        }
    }
}

/* RippleHeight: the wave height at a cell, from the phase the wave clock
 * has reached (WavePhase) scaled down linearly over the wave's
 * run, through FX_SinIdx of the phase. */
s32 daPicGate_c::RippleHeight(s32 r6) {
    unsigned short r4 = mWaveTimer;
    const WaveParams *wave;
    int r5res, r4res, sum;
    fx32 f;
    fx16 tv;

    if (r4 == 0)
        return 0;

    if (((unsigned char)((param1 >> PIC_GATE_PARAM_STATE_SHIFT) & PIC_GATE_PARAM_STATE_MASK)) == 0) {
        wave = mWaveParams;
        {
            /* Frames per cycle, then distance per frame: past the
               wavefront the picture is still flat. */
            int a = PIC_GATE_PHASE_CYCLE / wave->phaseStep;
            int b = wave->wavelength / a;
            if (r6 > b * (wave->duration - r4))
                return 0;
        }
    }

    r5res = WavePhase(r6);
    r4res = WaveAmplitude(mWaveParams->duration - mWaveTimer);

    f = FX_Div(r4res, mWaveParams->radius);
    sum = r4res + FX_MUL(-f, r6);
    if (sum < 0)
        sum = 0;

    tv = FX_SinIdx((unsigned short)r5res >> 4);
    return FX_MUL(tv, sum);
}

/* The wave's amplitude after n frames: it decays linearly from
 * amplitude to 0 over duration. */
s32 daPicGate_c::WaveAmplitude(s32 n) {
    const WaveParams *p = mWaveParams;
    int r4 = p->amplitude;
    int r1 = p->duration;
    int r = r4 / r1;
    return r4 - r * n;
}

/* The wave's phase at distance dist from the origin: dist * 0xffff /
 * wavelength, 4.12 fixed-point, minus the running phase mWavePhase. */
s32 daPicGate_c::WavePhase(s32 dist) {
    fx32 speed = FX_Div(PIC_GATE_PHASE_CYCLE, mWaveParams->wavelength);
    int result = FX_MUL(dist, speed);
    s16 cur = mWavePhase;
    return (s16)(result - cur);
}

/* Refresh every cell's planar distance from the wave origin (mWaveOrigin);
 * Vertex::dist feeds RippleHeight. The plain vector is initialized inside
 * the loop: b56 emits the retail block copy for that form.
 * flat is a POD VecFx32: its copy-init is the ROM's ldm/stm block move, where a
 * Vector3 copy is memberwise. */
void daPicGate_c::UpdateCellDistances() {
    int i;

    for (i = 0; i < mNumCells; i++) {
        Vertex *e = &mCells[i];
        VecFx32 flat = e->pos;
        flat.z = 0;
        e->dist = Vec3_Dist(&mWaveOrigin, &flat);
    }
}

/* BeginWave: the origin in cell space goes to mWaveOrigin, every cell's dist
 * is refreshed, then a WaveParams row is picked for this param1 shape
 * (front/back rows differ) and mWaveTimer reloads from it. */
void daPicGate_c::BeginWave(s32 a1, s32 a2, s32 a3) {
    u32 m8;
    int r0;
    unsigned char f;
    mWaveOrigin.x = a1;
    mWaveOrigin.y = a2;
    mWaveOrigin.z = 0;
    UpdateCellDistances();
    m8 = param1;
    r0 = 0;
    if ((unsigned char)((m8 >> PIC_GATE_PARAM_STATE_SHIFT) & PIC_GATE_PARAM_STATE_MASK) == PIC_GATE_STATE_CONTINUOUS_RIPPLE) {
        f = ((m8 >> PIC_GATE_PARAM_KIND_SHIFT) & PIC_GATE_PARAM_KIND_MASK);
        if (f == PIC_GATE_KIND_OWN_WAVE)
            r0 = PIC_GATE_WAVE_ROW_KIND_A;
        else if (f == PIC_GATE_KIND_TRANSLUCENT)
            r0 = PIC_GATE_WAVE_ROW_KIND_B;
    } else {
        switch ((unsigned char)(m8 & PIC_GATE_PARAM_WIDTH_MASK) + 1) {
        case 3: r0 = 0; break; /* 3 cells across: wave row 0 */
        case 4: r0 = 1; break; /* 4 cells: row 1 */
        case 5: r0 = 2; break; /* 5 cells: row 2 */
        case 6: r0 = 3; break; /* 6 cells: row 3 */
        case 7: r0 = 4; break; /* 7 cells: row 4 */
        case 16: r0 = 5; break; /* 16 cells: row 5 */
        }
        if (a3 != 0)
            r0 += PIC_GATE_NUM_FRONT_WAVE_ROWS;
    }
    mWaveParams = &sWaveParamsByShape[r0];
    mWaveTimer = mWaveParams->duration;
}

/* Init of state row 3: the picture's four border vertices, scaled by the
 * param1 width/height, with the s texture coordinate mirrored. */
void daPicGate_c::PlaceCornersMirrored() {
    mCorners[0].pos.x = 0;
    mCorners[0].pos.y = 0;
    mCorners[0].pos.z = 0;
    mCorners[0].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    mCorners[0].texCoord = GX_ST(PIC_GATE_TEXCOORD_EDGE, PIC_GATE_TEXCOORD_EDGE);
    mCorners[1].pos.x = (u8)(param1 & PIC_GATE_PARAM_WIDTH_MASK) * PIC_GATE_CELL_SIZE + PIC_GATE_CELL_SIZE;
    mCorners[1].pos.y = 0;
    mCorners[1].pos.z = 0;
    mCorners[1].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    mCorners[1].texCoord = GX_ST(0, PIC_GATE_TEXCOORD_EDGE);
    mCorners[2].pos.x = (u8)(param1 & PIC_GATE_PARAM_WIDTH_MASK) * PIC_GATE_CELL_SIZE + PIC_GATE_CELL_SIZE;
    mCorners[2].pos.y = (u8)((param1 >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK) * PIC_GATE_CELL_SIZE + PIC_GATE_CELL_SIZE;
    mCorners[2].pos.z = 0;
    mCorners[2].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    mCorners[2].texCoord = GX_ST(0, 0);
    mCorners[3].pos.x = 0;
    mCorners[3].pos.y = (u8)((param1 >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK) * PIC_GATE_CELL_SIZE + PIC_GATE_CELL_SIZE;
    mCorners[3].pos.z = 0;
    mCorners[3].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    mCorners[3].texCoord = GX_ST(PIC_GATE_TEXCOORD_EDGE, 0);
}

/* DrawFlat: the flat 2x2 quad for states 2/3. mMtx is composed onto the
 * camera matrix, scaled to 32, then each corner emits TEXCOORD, NORMAL and
 * one VTX_16 pair at >>8. */
void daPicGate_c::DrawFlat() {
    Matrix4x3 modelView;
    int i;
    Vertex *p;

    G3_PushMtx();
    MTX_Concat43(&mMtx, &gViewMtx, &modelView);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_LoadMtx43(&modelView);
    G3_LightVector(GX_LIGHTID_3, 0, 0, -FX16_CONST(1.0));
    G3_LightColor(GX_LIGHTID_3, GX_RGB(31, 31, 31));
    LoadMaterial();

    G3_Scale(FX32_CONST(32), FX32_CONST(32), FX32_CONST(32));
    G3_Begin(GX_BEGIN_QUADS);

    for (i = 0, p = mCorners; i < PIC_GATE_NUM_CORNERS; i++, p++) {
        REG_TEXCOORD = p->texCoord;
        REG_NORMAL = p->normal;
        G3_Vtx(p->pos.x >> 8, p->pos.y >> 8, p->pos.z >> 8);
    }

    G3_End();
    G3_PopMtx(1);
}

/* Empty. A no-op row for the state tables that need one. */
void daPicGate_c::UpdateFlat() {}

/* Init of state row 2, and the corners both mesh inits place: the same
 * vertices as PlaceCornersMirrored with s running the other way. */
void daPicGate_c::PlaceCorners() {
    mCorners[0].pos.x = 0;
    mCorners[0].pos.y = 0;
    mCorners[0].pos.z = 0;
    mCorners[0].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    mCorners[0].texCoord = GX_ST(0, PIC_GATE_TEXCOORD_EDGE);
    mCorners[1].pos.x = (u8)(param1 & PIC_GATE_PARAM_WIDTH_MASK) * PIC_GATE_CELL_SIZE + PIC_GATE_CELL_SIZE;
    mCorners[1].pos.y = 0;
    mCorners[1].pos.z = 0;
    mCorners[1].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    mCorners[1].texCoord = GX_ST(PIC_GATE_TEXCOORD_EDGE, PIC_GATE_TEXCOORD_EDGE);
    mCorners[2].pos.x = (u8)(param1 & PIC_GATE_PARAM_WIDTH_MASK) * PIC_GATE_CELL_SIZE + PIC_GATE_CELL_SIZE;
    mCorners[2].pos.y = (u8)((param1 >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK) * PIC_GATE_CELL_SIZE + PIC_GATE_CELL_SIZE;
    mCorners[2].pos.z = 0;
    mCorners[2].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    mCorners[2].texCoord = GX_ST(PIC_GATE_TEXCOORD_EDGE, 0);
    mCorners[3].pos.x = 0;
    mCorners[3].pos.y = (u8)((param1 >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK) * PIC_GATE_CELL_SIZE + PIC_GATE_CELL_SIZE;
    mCorners[3].pos.z = 0;
    mCorners[3].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    mCorners[3].texCoord = GX_ST(0, 0);
}

extern "C" void G3_MultMtx43(void *m);
extern int sGateTexCoordMatrix[];

/* DrawWave. The texture binds with normal-based texture coordinates
 * (GX_TEXGEN_NORMAL) and no repeat or flip, so each vertex sends only
 * NORMAL and its position at >>7. */
void daPicGate_c::DrawRippleEnvMapped() {
    Matrix4x3 modelView;
    int i, j;

    MTX_Concat43(&mMtx, &gViewMtx, &modelView);
    G3_PushMtx();
    G3_LoadTexMtxEnv(sGateTexCoordMatrix);
    G3_MultMtx43(&modelView);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_LoadMtx43(&modelView);
    G3_TexCoord(FX32_CONST(64), FX32_CONST(64));
    G3_LightVector(GX_LIGHTID_3, 0, 0, -FX16_CONST(1.0));
    G3_LightColor(GX_LIGHTID_3, GX_RGB(31, 31, 31));
    {
        struct Ov080Mat *m2 = (struct Ov080Mat *)mTexRecord;
        REG_DIF_AMB = m2->difAmb | PIC_GATE_AMBIENT_WHITE;
    }
    REG_SPE_EMI = ((struct Ov080Mat *)mTexRecord)->speEmi;
    {
        Ov080Mat *m2 = (Ov080Mat *)mTexRecord;
        G3_TexImageParam((GXTexFmt)PIC_GATE_TEX_FORMAT(m2->param), GX_TEXGEN_NORMAL,
                         (GXTexSizeS)PIC_GATE_TEX_SIZE_S(m2->param), (GXTexSizeT)PIC_GATE_TEX_SIZE_T(m2->param),
                         GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE,
                         (GXTexPlttColor0)((m2->param >> 29) & 1), m2->texAddr);
    }
    {
        struct Ov080Mat *m3 = (struct Ov080Mat *)mTexRecord;
        G3_TexPlttBase(m3->pltAddr, (GXTexFmt)PIC_GATE_TEX_FORMAT(m3->param));
    }
    REG_POLYGON_ATTR = PIC_GATE_POLYGON_ATTR_RIPPLE | ((((u8)((param1 >> PIC_GATE_PARAM_KIND_SHIFT) & PIC_GATE_PARAM_KIND_MASK)) == PIC_GATE_KIND_TRANSLUCENT) ? PIC_GATE_ALPHA_TRANSLUCENT : PIC_GATE_ALPHA_OPAQUE) << 16;
    G3_Scale(FX32_CONST(16), FX32_CONST(16), FX32_CONST(16));

    for (i = 0; i < mCols - 1; i++) {
        G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
        for (j = 0; j < mRows; j++) {
            Vertex *v1 = &mCells[i + j * mRows];
            Vertex *v2 = &mCells[(i + 1) + j * mRows];

            REG_NORMAL = v1->normal;
            G3_Vtx(v1->pos.x >> 7, v1->pos.y >> 7, v1->pos.z >> 7);
            REG_NORMAL = v2->normal;
            G3_Vtx(v2->pos.x >> 7, v2->pos.y >> 7, v2->pos.z >> 7);
        }
        G3_End();
    }
    G3_PopMtx(1);
}
