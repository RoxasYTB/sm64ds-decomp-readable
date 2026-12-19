#include "game/actors/object/painting.h"
#include "game/game_common.h"
#include "game/player/player_actor.h"
#include "engine/model/model_simple.h"
#include "engine/file/shared_file_ref.h"
#include "game/actors/enemy/monty_mole_matrix.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/gx/gx_3d_util.h"
#include "nitro/gx/gx_3d_immediate.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "nitro/hw/io_registers.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"
#include "audio/sound_ids.h"

#define PIC_GATE_LOAD_MATERIAL_WAVE_TIMER_FRAMES_LIMIT 0

#define PIC_GATE_POS_SHIFT 3
#define PIC_GATE_POLYGON_ATTR_FLAT 0x11f0088
#define PIC_GATE_POLYGON_ATTR_RIPPLE 0x01000088
#define PIC_GATE_ALPHA_OPAQUE 0x1f
#define PIC_GATE_ALPHA_TRANSLUCENT 0x14
#define PIC_GATE_KIND_TRANSLUCENT 7
#define PIC_GATE_KIND_OWN_WAVE 4
#define PIC_GATE_WAVE_ROW_KIND_A 12
#define PIC_GATE_WAVE_ROW_KIND_B 13
#define PIC_GATE_NUM_FRONT_WAVE_ROWS 6
#define PIC_GATE_TEXTURE_RECORD_SIZE 0x18
#define PIC_GATE_SMALL_PALETTE_SIZE 8
#define PIC_GATE_NORMAL_COMPONENT_MASK 0x3ff
#define PIC_GATE_NORMAL_FLAT_PACKED 0x1ff00000
#define PIC_GATE_PHASE_CYCLE 0xffff
#define PIC_GATE_NUM_CORNERS 4

#pragma defer_codegen off

extern "C" void G3_LoadMtx43(void *m);
void PlayBank3SoundAtPosition(u32 id, const Vector3 *pos);
u32   Vram_AllocPalette(const void *src, u32 size);
unsigned int Vram_AllocPaletteFromEnd(const void *src, unsigned int size);

extern Matrix4x3 gViewMtx;
extern const daPicGate_c::WaveParams sWaveParamsByShape[7];
extern SharedFilePtr *const sPictureModelFiles[19];
extern unsigned char sPictureTextureRecords[];
extern unsigned char sPictureTextureLoaded[];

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

s32 daPicGate_c::WaveAmplitude(s32 n) {
    const WaveParams *p = mWaveParams;
    int r4 = p->amplitude;
    int r1 = p->duration;
    int r = r4 / r1;
    return r4 - r * n;
}

s32 daPicGate_c::WavePhase(s32 dist) {
    fx32 speed = FX_Div(PIC_GATE_PHASE_CYCLE, mWaveParams->wavelength);
    int result = FX_MUL(dist, speed);
    s16 cur = mWavePhase;
    return (s16)(result - cur);
}

void daPicGate_c::UpdateCellDistances() {
    int i;

    for (i = 0; i < mNumCells; i++) {
        Vertex *e = &mCells[i];
        VecFx32 flat = e->pos;
        flat.z = 0;
        e->dist = Vec3_Dist(&mWaveOrigin, &flat);
    }
}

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
        case 3: r0 = 0; break;
        case 4: r0 = 1; break;
        case 5: r0 = 2; break;
        case 6: r0 = 3; break;
        case 7: r0 = 4; break;
        case 16: r0 = 5; break;
        }
        if (a3 != 0)
            r0 += PIC_GATE_NUM_FRONT_WAVE_ROWS;
    }
    mWaveParams = &sWaveParamsByShape[r0];
    mWaveTimer = mWaveParams->duration;
}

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

void daPicGate_c::UpdateFlat() {}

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
