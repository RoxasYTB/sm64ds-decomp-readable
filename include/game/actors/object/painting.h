#ifndef DAPICGATE_C_H
#define DAPICGATE_C_H

#include "base_types.h"
#include "game/game_common.h"
#include "game/actor/game_actor.h"
#include "nitro/fx/fx_types.h"

struct daPicGate_c : dActor_c {
    struct Vertex {
        VecFx32 pos;
        s32 dist;
        u32 normal;              

        u32 texCoord;
    };

    struct WaveParams {
        s32 amplitude;           
        s32 phaseStep;
        s32 wavelength;          
        s32 radius;              
        s32 duration;
    };

    typedef void (daPicGate_c::*StateFunc)();
    struct State {
        StateFunc init;
        StateFunc behavior;
        StateFunc render;
    };

    Matrix4x3 mMtx;
    Matrix4x3 mInvMtx;
    Vector3 mWaveOrigin;         
    Vertex mCorners[4];
    Vertex *mCells;
    State *mState;
    s32 mTexRecord;
    const WaveParams *mWaveParams;
    s32 mClosedPosX;
    s16 mWavePhase;
    u16 mWaveTimer;
    u16 mNumCells;
    u8  mCols;
    u8  mRows;

    virtual ~daPicGate_c();

    virtual s32   InitResources();
    virtual s32   CleanupResources();
    virtual s32   Behavior();
    virtual s32   Render();
    virtual void  OnPendingDestroy();

    void LoadMaterial();
    void BuildGateMatrix();
    u8 *LoadTexture(s32 picture);
    void HitTest();
    void BuildNormals();
    void FlattenFrame();
    s32 RippleHeight(s32 dist);
    s32 WaveAmplitude(s32 n);
    s32 WavePhase(s32 frames);
    void UpdateCellDistances();
    void BeginWave(s32 x, s32 y, s32 front);
    void PlaceCornersMirrored();
    void DrawFlat();
    void UpdateFlat();
    void PlaceCorners();
    void DrawRippleEnvMapped();

    void UpdateContinuousRipple();
    void InitContinuousRipple();
    void DrawRippleImage();
    void UpdateProximityRipple();
    void InitProximityRipple();
};

typedef char daPicGate_Vertex_size_must_be_0x18[
    sizeof(daPicGate_c::Vertex) == 0x18 ? 1 : -1];
typedef char daPicGate_c_size_must_be_0x1bc[sizeof(daPicGate_c) == 0x1bc ? 1 : -1];

#define PIC_GATE_CELL_SIZE FX32_CONST(100)
#define PIC_GATE_PARAM_WIDTH_MASK 15
#define PIC_GATE_PARAM_HEIGHT_SHIFT 4
#define PIC_GATE_PARAM_HEIGHT_MASK 15
#define PIC_GATE_TEXCOORD_EDGE 0x80000
#define PIC_GATE_NORMAL_FACING -0x1000
#define PIC_GATE_AMBIENT_WHITE (GX_RGB(31, 31, 31) << 16)
#define PIC_GATE_TEX_FORMAT(param) (((param) >> 26) & 7)
#define PIC_GATE_TEX_SIZE_S(param) (((param) >> 20) & 7)
#define PIC_GATE_TEX_SIZE_T(param) (((param) >> 23) & 7)
#define PIC_GATE_PARAM_KIND_SHIFT 8
#define PIC_GATE_PARAM_KIND_MASK 0x1f
#define PIC_GATE_PARAM_STATE_SHIFT 13
#define PIC_GATE_PARAM_STATE_MASK 3
#define PIC_GATE_STATE_CONTINUOUS_RIPPLE 1
#define PIC_GATE_STATE_FIRST_FLAT 2
#define PIC_GATE_FLAT_GRID_DIM 2

#endif
