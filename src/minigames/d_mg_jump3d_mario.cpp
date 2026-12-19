//cpp
/* dMgJump3DMario_c: one of the three Marios the two jump minigames
 * (Bounce and Pounce, MG_JUMP and MG_JUMP2) hold as mPlayers[3].
 *
 * A pointer-to-member state machine: mState points at the current State*
 * method. Each update applies gravity, integrates mVel into mPos, runs the
 * current state and re-projects the screen position. Tap near Mario and he
 * bounces; miss and he damps out and respawns.
 *
 * Source order is ROM order, which `#pragma defer_codegen off` keeps; do not
 * reorder. The destructor is not virtual, so the first declared virtual
 * (GetPos) is the key function and this file emits the vtable.
 *
 * decl_common.h is left out because four of the data symbols here collide
 * with its spellings.
 *
 * leftovers:
 * - The helper functions and data_ov006_ tables have no header or name yet.
 * - The int* zeroing of Mtx in Draw and the `int t` temp in LoadResources
 *   are codegen-pinned; each site carries its measured note.
 */

#pragma defer_codegen off

#include "common.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "MgCamera.h"
#include "dMgJump3DMario_c.h"
#include "SharedFilePtr.h"
#include "OAM.h"
#include "OamAttr.h"
#include "PlayerInput.h"
#include "fBase_c.h"
#include "Sound.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Matrix2x2.h"
#include "math/Approach.h"
#include "LevelRng.h"
#include "nitro/fx/fx_cp.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "sound_data.h"
#include "dExtFrameCtrl_c.h"
#include "mg_profile_ids.h"

/* File ids of the models, animations and texture sequences loaded below. */
#define ASSET_MARIO_MODEL_MG_BMD 0x0216
#define ASSET_2JMP1_BCA          0x801d
#define ASSET_JUMP_BCA           0x8078
#define ASSET_ROLL_JUMP_BCA      0x808e
#define ASSET_SDOWN_BCA          0x8092
#define ASSET_STRUGGLE_BCA       0x80a4
#define ASSET_WJMP_BCA           0x80be
#define JUMP3D_MAX_TUNING        0x3000
#define JUMP3D_MARIO_SIZE        0xb8 /* sizeof dMgJump3DMario_c, the stride of the pool */
#define JUMP3D_LAYOUT_SIZE       0x24 /* bytes per sJump3DRoundLayouts entry */
#define JUMP3D_LAYOUT_SLOT_SIZE  0xc  /* bytes per slot of a layout */
#define JUMP3D_NUM_ADAPTERS      3
#define JUMP3D_PUFF_Y            0xc0
#define JUMP3D_DAMP_FRAMES       40
#define JUMP3D_RESPAWN_FRAMES    32
#define JUMP3D_SPAWN_WAIT_FRAMES 60
#define JUMP3D_TOUCH_DY          0x20 /* a Mario is hit by a tap within a box centred this many px above its screen y ... */
#define JUMP3D_TOUCH_HALF_W      0x18 /* ... of this half width ... */
#define JUMP3D_TOUCH_HALF_H      0x26 /* ... and half height */
#define JUMP3D_SCREEN_CENTER_X   0x80
#define JUMP3D_SPAWN_SPREAD      0xc0
#define JUMP3D_STEP_FRAME_A      0xc  /* animation frames on which the step sound plays */
#define JUMP3D_STEP_FRAME_B      0x18
#define JUMP3D_CMD_HIT           1 /* mCommand: the scene tapped this Mario */
#define JUMP3D_CMD_HOLD          2 /* mCommand: the scene asks him to hold */
#define JUMP3D_ANIM_WALL_JUMP    2 /* mAnimIdx: entry of sJump3DAnimTable played on a wall bounce (the wall jump) */
#define JUMP3D_TURN_DIVISOR      2 /* UpdateAngle: he closes half of the remaining turn each frame, up to 22.5 degrees */

static const int kWallX = 0x6c000;   /* mPos.x clamp: the arena walls */
static const int kScreenYMax = 0xbc; /* past this mScreenY the Mario damps out */
static const int kAnimSpeed = 0x800; /* SetAnim speed every install uses */

/* Everything this file calls or reads that no header declares. Keep it
 * above the first function. */
extern "C" {

void PlayBank2AtScreenX(int a, int b);

/* Tuning words, read as plain ints. */
int sJump3DBounceVy = 0x5000;
int sJump3DRiseVy = 0x4c00;
int sJump3DStartVx = 0x180;
int sJump3DFallSpeed = 0xffffdc00;
int sJump3DGravityStep = 224;
int sJump3DMoveSpeed = 0x200;
int sJump3DMariosLeft;
int sJump3DRisenOutCount;

/* The six anim files LoadResources loads. The destructor clears only
 * five of them; sJump3DAnimRollJump survives in the ROM too. */
BCA_File *sJump3DAnimSdown;
BCA_File *sJump3DAnimDoubleJump1;
BCA_File *sJump3DAnimRollJump;
BCA_File *sJump3DAnimWallJump;
BCA_File *sJump3DAnimStruggle;
BCA_File *sJump3DAnimJump;

/* Slots the current mAnimIdx (0/1/2) picks the anim file from. */
BCA_File **sJump3DAnimTable[] = {&sJump3DAnimJump, &sJump3DAnimDoubleJump1, &sJump3DAnimWallJump};

extern AnimFile sJump3DMarioWallJumpAnimFile;
extern AnimFile sJump3DMarioSdownAnimFile;
extern AnimFile sJump3DMarioStruggleAnimFile;
extern ModelFileA gMarioModelMgModelFile;
extern AnimFile sJump3DMarioRollJumpAnimFile;
extern AnimFile sJump3DMarioJumpAnimFile;
extern AnimFile sJump3DMarioDoubleJump1AnimFile;

/* The pool the minigame scenes hand in: count, base pointer, level, round
 * and the three player slots. */
int sJump3DArrangeLevel;
int sJump3DLayout;
int sJump3DMarioCount;
char *sJump3DMarioPool;
extern char *sJumpAdapters[];

/* Input gate, spin phase and the model sprite list Draw hands OAM::Render. */
u8 sJump3DInputEnabled;
u16 sJump3DSpinAngle;
extern struct MgCamera *sMgMainCamera;
extern MgCamera *sMgCurCamera;
extern "C" OamAttr sJump3DMarkerOam[1];
OamAttr *sJump3DMarkerSprite = sJump3DMarkerOam;

extern fBase_c *gCurrentScene;

} /* extern "C" */
void Sound_PlayBank1Panned(int a, int b, int c);
int SetModelFileOf(SharedFilePtr *f, dExtModel_c *m, int extra);
void D3D_PlaySeAtX(int a, int b);
void Puff_Spawn(int a, int b);
void Puff_DrawAll(void);
void Puff_UpdateAll(void);
void Puff_ClearAll(int a, OamAttr **b);

void Jump3D_SetTuning(int a) {
    int b;
    if (a > JUMP3D_MAX_TUNING) a = JUMP3D_MAX_TUNING;
    b = FX_Sqrt(a);
    sJump3DFallSpeed = FX_MUL(b, -FX32_CONST(2.25));
    sJump3DGravityStep = FX_MUL(a, FX32_CONST(0.0546875));
    sJump3DRiseVy = FX_MUL(b, FX32_CONST(4.75));
    sJump3DMoveSpeed = FX_MUL(b, FX32_CONST(0.125));
    sJump3DStartVx = FX_MUL(b, FX32_CONST(0.09375));
    sJump3DBounceVy = FX_MUL(b, FX32_CONST(5.0));
}

void Jump3D_DrawAll(void) {
    int i;
    for (i = 0; i < sJump3DMarioCount; i++) {
        ((dMgJump3DMario_c *)(sJump3DMarioPool + i * JUMP3D_MARIO_SIZE))->Draw();
    }
    Puff_DrawAll();
}

void Jump3D_UpdateAll(void) {
    int i;
    sJump3DSpinAngle = sJump3DSpinAngle + DEG(11.25);
    for (i = 0; i < sJump3DMarioCount; i++) {
        ((dMgJump3DMario_c *)(sJump3DMarioPool + i * JUMP3D_MARIO_SIZE))->Update();
    }
    Puff_UpdateAll();
}

extern "C" void Jump3D_Arrange(u32 a0, u32 a1)
{
    int i;
    int x;
    sJump3DArrangeLevel = a0;
    sJump3DLayout = a1;
    if (a0 < 5) {
        x = a0 * FX32_CONST(0.078125) + FX32_CONST(1.0);
    } else {
        x = (a0 % 5 + a0 / 5) * FX32_CONST(0.15625) + FX32_CONST(1.0);
    }
    Jump3D_SetTuning(x);
    if ((u32)sJump3DArrangeLevel % 5 == 0) {
        sJump3DMariosLeft = sJump3DMarioCount;
    }
    for (i = 0; i < sJump3DMarioCount; i++) {
        ((dMgJump3DMario_c *)(sJump3DMarioPool + i * JUMP3D_MARIO_SIZE))->HideAndIdle();
    }
    Puff_ClearAll(sJump3DMarioCount - sJump3DMariosLeft, 0);
    sJump3DRisenOutCount = 0;
}

void Jump3D_DisableInput(void) {
    sJump3DInputEnabled = 0;
}

void Jump3D_EnableInput(void) {
    sJump3DInputEnabled = 1;
}

void Jump3D_RestoreCount(void) {
    ApproachLinear(sJump3DMariosLeft, sJump3DMarioCount, 1);
}

/* Returns 1 when every Mario in the pool is in StateIdle, else 0. */
int Jump3D_AllIdle(void) {
    int i;
    for (i = 0; i < sJump3DMarioCount; i++) {
        if (((dMgJump3DMario_c *)sJump3DMarioPool)[i].mState != &dMgJump3DMario_c::StateIdle)
            return 0;
    }
    return 1;
}

void Jump3D_SetLowGravity(void) {
    int i;
    int off;
    i = 0;
    sJump3DGravityStep = FX32_CONST(0.0625);
    sJump3DFallSpeed = -FX32_CONST(4.5);
    if (sJump3DMarioCount <= 0)
        return;
    off = 0;
    do {
        ((dMgJump3DMario_c *)(sJump3DMarioPool + off))->StartFallOut();
        ((dMgJump3DMario_c *)(sJump3DMarioPool + off))->UpdateModelMatrix();
        i++;
        off += JUMP3D_MARIO_SIZE;
    } while (i < sJump3DMarioCount);
}

void Jump3D_StopGravity(void) {
    int n = sJump3DMarioCount;
    int i = 0;
    int off;
    sJump3DGravityStep = 0;
    if (n <= 0)
    {
        return;
    }
    off = 0;
    do
    {
        ((dMgJump3DMario_c *)(sJump3DMarioPool + off))->StartRiseOut();
        ((dMgJump3DMario_c *)(sJump3DMarioPool + off))->UpdateModelMatrix();
        i++;
        off += JUMP3D_MARIO_SIZE;
    } while (i < sJump3DMarioCount);
}

/* One Mario's start in a round layout: three per layout (0x24 bytes). */
struct Jump3DLayoutSlot {
    int windUpTimer; /* 0x00: StartWindUp's timer */
    int x;           /* 0x04: start mPos.x */
    int vxScale;     /* 0x08: 20.12 factor on sJump3DStartVx, giving mVel.x */
};
typedef char Jump3DLayoutSlot_size_must_be_0xc[sizeof(Jump3DLayoutSlot) == 0xc ? 1 : -1];

extern "C" const VecFx32 sJump3DMarioScale = {0x2000, 0x2000, 0x2000};

extern "C" const Jump3DLayoutSlot sJump3DRoundLayouts[15][3] = {
    {
        {0, 0, 0},
        {128, -0x20000, -0x1000},
        {256, 0x20000, 0x1000},
    },
    {
        {0, 0, 0x1000},
        {64, 0x18000, 0},
        {128, 0x30000, -0x1000},
    },
    {
        {0, -0x20000, 0x1000},
        {32, -0x10000, 0x800},
        {64, 0, 0},
    },
    {
        {0, 0, 0},
        {0, -0xc000, -0x1000},
        {0, -0x18000, -0x2000},
    },
    {
        {0, -0x10000, -0x800},
        {0, 0x10000, 0x800},
        {0, 0, 0},
    },
    {
        {0, -0x40000, -0x800},
        {0, 0, -0x800},
        {0, 0x40000, 0x800},
    },
    {
        {0, 0, 0},
        {32, -0x20000, 0x800},
        {64, -0x40000, 0x1000},
    },
    {
        {0, -0x20000, 0x1000},
        {32, -0x10000, 0x800},
        {64, 0, 0},
    },
    {
        {0, 0, 0},
        {0, -0xc000, -0x1000},
        {0, -0x18000, -0x2000},
    },
    {
        {0, -0x10000, -0x800},
        {0, 0x10000, 0x800},
        {0, 0, 0},
    },
    {
        {0, 0, 0},
        {0, -0x20000, -0x1000},
        {0, 0x20000, 0x1000},
    },
    {
        {0, 0, 0},
        {0, -0x18000, 0},
        {0, -0x30000, 0},
    },
    {
        {0, 0, 0},
        {96, -0x20000, -0x800},
        {96, 0x20000, 0x800},
    },
    {
        {0, -0x5c000, 0},
        {64, 0x5c000, 0},
        {128, -0x5c000, 0},
    },
    {
        {0, -0x20000, -0x1000},
        {0, 0x20000, 0x1000},
        {48, 0, 0},
    },
};

void Jump3D_StartRoundLayout(void) {
    int i;
    int eoff;
    int ooff;

    i = 0;
    if (sJump3DMarioCount <= 0)
        return;
    eoff = 0;
    ooff = 0;
    do {
        Jump3DLayoutSlot *e =
            (Jump3DLayoutSlot *)((char *)sJump3DRoundLayouts + sJump3DLayout * JUMP3D_LAYOUT_SIZE + eoff);
        s16 windUp = e->windUpTimer;
        ((dMgJump3DMario_c *)(sJump3DMarioPool + ooff))->StartWindUp(windUp);
        ((dMgJump3DMario_c *)(sJump3DMarioPool + ooff))->mPos.x = e->x;
        {
            int s = sJump3DStartVx;
            int c = e->vxScale;
            ((dMgJump3DMario_c *)(sJump3DMarioPool + ooff))->mVel.x = FX_MUL(s, c);
        }
        ((dMgJump3DMario_c *)(sJump3DMarioPool + ooff))->UpdateModelMatrix();
        i++;
        eoff += JUMP3D_LAYOUT_SLOT_SIZE;
        ooff += JUMP3D_MARIO_SIZE;
    } while (i < sJump3DMarioCount);
}

extern "C" int Jump3D_InitPool(char *base, int count)
{
    int i;
    int off;
    sJump3DMarioPool = base;
    sJump3DMarioCount = count;
    sJump3DMariosLeft = count;
    i = 0;
    if (count > 0) {
        off = i;
        do {
            char *q;
            if (!((dMgJump3DMario_c *)(sJump3DMarioPool + off))->LoadResources())
                return 0;
            ((dMgJump3DMario_c *)(sJump3DMarioPool + off))->HideAndIdle();
            ((dMgJump3DMario_c *)(sJump3DMarioPool + off))->UpdateModelMatrix();
            q = sJump3DMarioPool + off;
            if (i < JUMP3D_NUM_ADAPTERS)
                sJumpAdapters[i] = q;
            i++;
            off += JUMP3D_MARIO_SIZE;
        } while (i < sJump3DMarioCount);
    }
    sJump3DFallSpeed = -0x1e00;
    return 1;
}

/* Vtable slot 2: 1 once Mario has left StateIdle and StateWindUp. */
int dMgJump3DMario_c::IsLaunched() {
    int r = 0;
    int m = 1;

    if (mState == &dMgJump3DMario_c::StateIdle)
        m = 0;
    if (m != 0) {
        m = 1;
        if (mState == &dMgJump3DMario_c::StateWindUp)
            m = 0;
        if (m != 0)
            r = 1;
    }
    return r;
}

/* Vtable slot 1. */
void *dMgJump3DMario_c::GetVelocity() {
    return &mVel;
}

/* Vtable slot 0, and the key function. */
void *dMgJump3DMario_c::GetPos() {
    return &mPos;
}

/* Rebuilds the model matrix from mPos and mAngleY. */
void dMgJump3DMario_c::UpdateModelMatrix()
{
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngleY);
    mAnmModel.mat4x3 = gScratchMtx;
}

/* OAM shadow sprite plus the model render. */
void dMgJump3DMario_c::Draw()
{
    short screen[2];
    int scaleX;
    int scaleY;
    int wave;
    Matrix2x2 mtx;

    if (mVisible == 0)
        return;

    if (sJump3DInputEnabled != 0) {
        Camera_ProjectToScreen16(sMgCurCamera, &mPos, screen);

        wave = FX_SinIdx(sJump3DSpinAngle >> 4);
        screen[1] = screen[1] - (((wave << 2) + FX32_CONST(48)) >> 12);
        scaleX = FX_Inv((wave >> 2) + FX32_CONST(1.0));

        scaleY = -FX_Inv((FX_CosIdx(sJump3DSpinAngle >> 4) >> 2) + FX32_CONST(1.0));

        /* Zero it through `int *`: writing mtx.a..mtx.d instead costs 11 words
           (notes/experiments/jump3d-2711-mtx-intptr-zeroing.md). */
        int *mp = (int *)&mtx;
        mp[0] = 0; mp[1] = 0; mp[2] = 0; mp[3] = 0;
        mtx.m11 = scaleY;
        mtx.m00 = scaleX;
        OAM::Render(false, sJump3DMarkerSprite, screen[0], screen[1], -1, -1, &mtx);
    }

    mAnmModel.Render(&sJump3DMarioScale);
}

/* The per-frame update: gravity, integrate, dispatch mState. */
void dMgJump3DMario_c::Update()
{
    ApproachLinear(mVel.y, sJump3DFallSpeed, sJump3DGravityStep);
    VEC_Add(&mPos, &mVel, &mPos);
    (this->*mState)();
    Camera_ProjectToScreen16(sMgMainCamera, &mPos, &mScreenX);
    UpdateModelMatrix();
    mAnmModel.dExtFrameCtrl_c::Advance();
}

void dMgJump3DMario_c::StateDamp()
{
    mTimer -= 1;
    if (mTimer == 0) {
        ApproachLinear(sJump3DMariosLeft, 0, 1);
        Sound::PlayBank2_2D(NCS_SE_MGM_HERU_MARIO);
        Puff_Spawn(mScreenX, JUMP3D_PUFF_Y);
        EnterRespawn();
        return;
    }
    mVel.x = FX_MUL(mVel.x, FX32_CONST(0.75));
    if (mPos.x < -kWallX) {
        mPos.x = -kWallX;
        return;
    }
    if (mPos.x > kWallX)
        mPos.x = kWallX;
}


void dMgJump3DMario_c::EnterDamp()
{
    if (sJump3DMariosLeft > 1)
        Sound::PlayBank2_2D(NCS_SE_MGS_MVFALL2);
    else
        Sound::PlayBank2_2D(NCS_SE_MGS_MVFALL1);
    mAnmModel.SetAnim(sJump3DAnimStruggle, ANIM_LOOP, kAnimSpeed, 0);
    mTimer = JUMP3D_DAMP_FRAMES;
    mState = &dMgJump3DMario_c::StateDamp;
}


void dMgJump3DMario_c::StateHold()
{
    u32 idx = gActivePlayerSlot;
    int flag = 0;

    if (gTouchInfo[idx].held != 0) {
        if (gTouchInfo[idx].edge != 0) {
            flag = 1;
        }
    }
    if (flag != 0) {
        /* Keep reusing `flag` here: reading the table straight into `b`
           costs 5 words (notes/experiments/jump3d-2711-statehold-flag-reuse.md). */
        flag = gTouchInfo[idx].y;
        int b = flag;
        int x = mScreenY - JUMP3D_TOUCH_DY;
        int dz = mScreenX - gTouchInfo[idx].x;
        if (dz < 0) {
            dz = -dz;
        }
        if (dz < JUMP3D_TOUCH_HALF_W) {
            int dx = x - b;
            if (dx < 0) {
                dx = -dx;
            }
            if (dx < JUMP3D_TOUCH_HALF_H) {
                ApproachLinear2(mTimer, 0, 8 /* frames removed per held frame */);
            }
        }
    }
    {
        int v = mPos.x;
        if (v < -kWallX) {
            v = -kWallX;
        } else if (v > kWallX) {
            v = kWallX;
        }
        mPos.x = v;
    }
    if (mCommand == 1) {
        mCommand = 0;
        mVel.y = sJump3DBounceVy;
        EnterHit();
    } else if (ApproachLinear2(mTimer, 0, 1)) {
        mCommand = 0;
        if (mVel.y > 0) {
            EnterBounce();
            StateBounce();
        } else {
            EnterMove();
            StateMove();
        }
    } else {
        if (mScreenY < kScreenYMax) {
            return;
        }
        EnterDamp();
    }
}


void dMgJump3DMario_c::EnterHold()
{
    Vector3 v;

    Vec3_Sub(&v, &mPos, &mAnchor);
    if (NormalizeVec3IfNonZero(&v) != 0) {
        mVel.x = v.x;
        mVel.y = v.y;
        mVel.z = v.z;
    } else {
        mVel.x = -mVel.x;
        mVel.y = -mVel.y;
    }
    mAnmModel.SetAnim(sJump3DAnimSdown, ANIM_PLAY_ONCE, kAnimSpeed, 0);
    mAnmModel.dExtFrameCtrl_c::currFrame = 0;
    Sound_PlayBank1Panned(0, NCS_SE_VO_DAMAGE_S, mPos.x);
    mTimer = JUMP3D_RESPAWN_FRAMES;
    mState = &dMgJump3DMario_c::StateHold;
}


void dMgJump3DMario_c::StateMove()
{
    u16 st = mCommand;

    if (st == JUMP3D_CMD_HIT) {
        mCommand = 0;
        mVel.y = sJump3DBounceVy;
        if (mAnimIdx != 0)
            mAnimIdx = 0;
        else
            mAnimIdx = 1;
        EnterHit();
        return;
    }
    if (st == JUMP3D_CMD_HOLD) {
        mCommand = 0;
        EnterHold();
        return;
    }

    {
        int flag = 0;
        u8 idx = gActivePlayerSlot;
        if (gTouchInfo[idx].held != 0 && gTouchInfo[idx].edge != 0)
            flag = 1;

        if (flag != 0) {
            s16 y = mScreenY;
            int ax = gTouchInfo[idx].x;
            int az = gTouchInfo[idx].y;
            int dx = mScreenX - ax;
            int ym = (int)y - JUMP3D_TOUCH_DY;
            int t = dx < 0 ? -dx : dx;

            if (t < JUMP3D_TOUCH_HALF_W) {
                t = ym - az;
                if (t < 0) t = -t;
                if (t < JUMP3D_TOUCH_HALF_H && (int)y < kScreenYMax) {
                    Vector3 v;
                    v.x = (ax - JUMP3D_SCREEN_CENTER_X) << 12;
                    v.y = (-az) << 12;
                    v.z = 0;
                    mVel.y = sJump3DRiseVy;
                    mVel.x = sJump3DMoveSpeed * dx;
                    if (mAnimIdx != 0)
                        mAnimIdx = 0;
                    else
                        mAnimIdx = 1;
                    mAnmModel.SetAnim((*sJump3DAnimTable[mAnimIdx]), ANIM_PLAY_ONCE, kAnimSpeed, 0);
                    mAnmModel.dExtFrameCtrl_c::currFrame = 0;
                    Particle::System::NewSimple(kPtclMgJump3DJumpA, mPos.x << 3, mPos.y << 3,
                                                mPos.z << 3);
                    Particle::System::NewSimple(kPtclMgJump3DJumpB, v.x << 3, v.y << 3, v.z << 3);
                    Particle::System::NewSimple(kPtclMgJump3DJumpC, v.x << 3, v.y << 3, v.z << 3);
                    Sound_PlayBank1Panned(0, mAnimIdx, mPos.x);
                    PlayBank2AtScreenX(NCS_SE_MGS_MPUSH, mScreenX << 12);
                    EnterBounce();
                }
            }
        }
    }

    if (mScreenY > kScreenYMax) {
        EnterDamp();
        return;
    }

    {
        int pos = mPos.x;
        if (pos < -kWallX && mVel.x < 0) {
            mVel.x = -FX_MUL(mVel.x, FX32_CONST(0.8125));
            if (mVel.y > 0) {
                mAnimIdx = JUMP3D_ANIM_WALL_JUMP;
                mAnmModel.SetAnim((*sJump3DAnimTable[mAnimIdx]), ANIM_PLAY_ONCE, kAnimSpeed, 0);
                mAnmModel.dExtFrameCtrl_c::currFrame = 0;
                Sound_PlayBank1Panned(0, mAnimIdx, mPos.x);
            }
        } else if (pos > kWallX && mVel.x > 0) {
            mVel.x = -FX_MUL(mVel.x, FX32_CONST(0.8125));
            if (mVel.y > 0) {
                mAnimIdx = JUMP3D_ANIM_WALL_JUMP;
                mAnmModel.SetAnim((*sJump3DAnimTable[mAnimIdx]), ANIM_PLAY_ONCE, kAnimSpeed, 0);
                mAnmModel.dExtFrameCtrl_c::currFrame = 0;
                Sound_PlayBank1Panned(0, mAnimIdx, mPos.x);
            }
        }
    }

    if (mVel.x > 0) {
        UpdateAngle(mAngleY, DEG(56.25), JUMP3D_TURN_DIVISOR, DEG(22.5));
        return;
    }
    UpdateAngle(mAngleY, -DEG(56.25), JUMP3D_TURN_DIVISOR, DEG(22.5));
}


void dMgJump3DMario_c::EnterMove()
{
    mState = &dMgJump3DMario_c::StateMove;
}


void dMgJump3DMario_c::StateFallOut()
{
    if (mPos.y >= -FX32_CONST(288))
        return;
    mVel.y = 0;
    HideAndIdle();
}


void dMgJump3DMario_c::StartFallOut()
{
    if (mState == &dMgJump3DMario_c::StateRespawn) {
        mVel.y = 0;
        HideAndIdle();
    } else {
        mVel.x = 0;
        mVel.y = FX32_CONST(2);
        Sound::PlayBank2_2D(NCS_SE_MGS_MVFALL1);
        mAnmModel.SetAnim(sJump3DAnimStruggle, ANIM_LOOP, kAnimSpeed, 0);
        mAnmModel.dExtFrameCtrl_c::currFrame = 0;
        mState = &dMgJump3DMario_c::StateFallOut;
    }
}

void dMgJump3DMario_c::StateRiseOut()
{
    if (mAnmModel.file == sJump3DAnimRollJump) {
        if (mAnmModel.dExtFrameCtrl_c::WillHitFrame(JUMP3D_STEP_FRAME_A) ||
            mAnmModel.dExtFrameCtrl_c::WillHitFrame(JUMP3D_STEP_FRAME_B))
            D3D_PlaySeAtX(NCS_SE_MGS_MJUMP1, mPos.x);
    }
    if (mPos.y <= FX32_CONST(384))
        return;
    mVel.y = 0;
    sJump3DRisenOutCount++;
    HideAndIdle();
}


void dMgJump3DMario_c::StartRiseOut()
{
    mVel.x = 0;
    mVel.y = sJump3DRiseVy;
    mAnmModel.SetAnim(sJump3DAnimRollJump, ANIM_PLAY_ONCE, kAnimSpeed, 0);
    mAnmModel.dExtFrameCtrl_c::currFrame = 0;
    Sound::PlayBank2_2D(NCS_SE_MGH_YUPPI);
    PlayBank2AtScreenX(NCS_SE_MGS_MJUMP1, mScreenX << 12);
    mState = &dMgJump3DMario_c::StateRiseOut;
}

void dMgJump3DMario_c::EnterHit()
{
    mAnmModel.SetAnim(sJump3DAnimRollJump, ANIM_PLAY_ONCE, kAnimSpeed, 0);
    mAnmModel.dExtFrameCtrl_c::currFrame = 0;
    if (mState == &dMgJump3DMario_c::StateWindUp) {
        PlayBank2AtScreenX(NCS_SE_MGH_YAHHA, mScreenX << 12);
    } else {
        Sound_PlayBank1Panned(0, NCS_SE_VO_JUMP_B0, mPos.x);
    }
    PlayBank2AtScreenX(NCS_SE_MGS_MJUMP1, mScreenX << 12);
    mState = &dMgJump3DMario_c::StateBounce;
}


void dMgJump3DMario_c::StateBounce()
{
    if (mVel.y < 0) {
        EnterMove();
        StateMove();
        return;
    }

    if (mAnmModel.file == sJump3DAnimRollJump) {
        if (mAnmModel.dExtFrameCtrl_c::WillHitFrame(JUMP3D_STEP_FRAME_A) != 0 ||
            mAnmModel.dExtFrameCtrl_c::WillHitFrame(JUMP3D_STEP_FRAME_B) != 0)
            D3D_PlaySeAtX(NCS_SE_MGS_MJUMP1, mPos.x);
    }

    if (mPos.x < -kWallX && mVel.x < 0) {
        mVel.x = -FX_MUL(mVel.x, FX32_CONST(0.8125));
        if (mVel.y > 0) {
            mAnimIdx = JUMP3D_ANIM_WALL_JUMP;
            mAnmModel.SetAnim((*sJump3DAnimTable[mAnimIdx]), ANIM_PLAY_ONCE, kAnimSpeed, 0);
            mAnmModel.dExtFrameCtrl_c::currFrame = 0;
            Sound_PlayBank1Panned(0, mAnimIdx, mPos.x);
        }
    } else if (mPos.x > kWallX && mVel.x > 0) {
        mVel.x = -FX_MUL(mVel.x, FX32_CONST(0.8125));
        if (mVel.y > 0) {
            mAnimIdx = JUMP3D_ANIM_WALL_JUMP;
            mAnmModel.SetAnim((*sJump3DAnimTable[mAnimIdx]), ANIM_PLAY_ONCE, kAnimSpeed, 0);
            mAnmModel.dExtFrameCtrl_c::currFrame = 0;
            Sound_PlayBank1Panned(0, mAnimIdx, mPos.x);
        }
    } else {
        u16 t = mCommand;
        if (t == JUMP3D_CMD_HIT) {
            mCommand = 0;
            mVel.y = sJump3DBounceVy;
            EnterHit();
            return;
        }
        if (t == JUMP3D_CMD_HOLD) {
            mCommand = 0;
            EnterHold();
            return;
        }
    }

    if (mVel.x > 0)
        UpdateAngle(mAngleY, DEG(56.25), JUMP3D_TURN_DIVISOR, DEG(22.5));
    else
        UpdateAngle(mAngleY, -DEG(56.25), JUMP3D_TURN_DIVISOR, DEG(22.5));
}


void dMgJump3DMario_c::EnterBounce()
{
    mState = &dMgJump3DMario_c::StateBounce;
}


void dMgJump3DMario_c::StateWindUp()
{
    if (ApproachLinear2(mTimer, 0, 1) == 0) {
        mPos.y = 0;
        return;
    }
    mVisible = 1;
    mPos.y = 0;
    mVel.x = mVel.x << 1;
    mVel.y = sJump3DRiseVy;
    mCommand = 0;
    EnterHit();
}


void dMgJump3DMario_c::StartWindUp(int timer)
{
    mTimer = timer;
    mState = &dMgJump3DMario_c::StateWindUp;
}

void dMgJump3DMario_c::StateIdle()
{
    mPos.y = 0;
}


void dMgJump3DMario_c::HideAndIdle()
{
    mVisible = 0;
    mPos.y = 0;
    mState = &dMgJump3DMario_c::StateIdle;
}

void dMgJump3DMario_c::StateRespawn()
{
    fx32 rnd;
    int speed;

    mTimer -= 1;
    if (mTimer == 0) {
        mPos.y = FX32_CONST(256);
        rnd = RAND_FX();
        mPos.x = (rnd - FX32_CONST(0.5)) * JUMP3D_SPAWN_SPREAD; /* x: random spread of +/-96 px */
        mVel.y = 0;
        speed = sJump3DMoveSpeed;
        rnd = RAND_FX();
        mVel.x = FX_MUL((rnd - FX32_CONST(0.5)) << 1, speed);
        mAnmModel.SetAnim(sJump3DAnimWallJump, ANIM_PLAY_ONCE, kAnimSpeed, 0);
        EnterMove();
        return;
    }
    mPos.y = FX32_CONST(256);
    mVel.y = 0;
}


void dMgJump3DMario_c::EnterRespawn()
{
    mTimer = JUMP3D_SPAWN_WAIT_FRAMES;
    mPos.y = FX32_CONST(256);
    mVel.y = 0;
    mAnmModel.SetAnim(sJump3DAnimWallJump, ANIM_PLAY_ONCE, kAnimSpeed, 0);
    mState = &dMgJump3DMario_c::StateRespawn;
}


/* Loads the model and the six anims. */
int dMgJump3DMario_c::LoadResources()
{
    /* Keep `t`: folding the comparison into the `if` below shrinks
       the function to 0x160 bytes against the ROM's 0x16c
       (notes/experiments/jump3d-2711-87d0-int-temp.md). */
    int t;

    if (gMarioModelMgModelFile.SetModelFileOf(&mAnmModel, 1) == 0)
        return 0;

    sJump3DAnimJump = dExtFrameCtrl_c::LoadFile(sJump3DMarioJumpAnimFile);
    sJump3DAnimDoubleJump1 = dExtFrameCtrl_c::LoadFile(sJump3DMarioDoubleJump1AnimFile);
    sJump3DAnimRollJump = dExtFrameCtrl_c::LoadFile(sJump3DMarioRollJumpAnimFile);
    sJump3DAnimWallJump = dExtFrameCtrl_c::LoadFile(sJump3DMarioWallJumpAnimFile);
    sJump3DAnimSdown = dExtFrameCtrl_c::LoadFile(sJump3DMarioSdownAnimFile);
    sJump3DAnimStruggle = dExtFrameCtrl_c::LoadFile(sJump3DMarioStruggleAnimFile);

    mAnimIdx = 0;
    if (sMgMainCamera != 0)
        Camera_ProjectToScreen16(sMgMainCamera, &mPos, &mScreenX);

    t = gCurrentScene->actorID == MG_PROFILE_JUMP2;
    if (t != 0) {
        mAnmModel.SetDiffuseColor(GX_RGB(31, 31, 31));
        mAnmModel.SetAmbientColor(GX_RGB(16, 16, 0));
    }
    mAnmModel.SetAnim(sJump3DAnimJump, ANIM_PLAY_ONCE, kAnimSpeed, 0);

    HideAndIdle();
    return 1;
}

dMgJump3DMario_c::~dMgJump3DMario_c()
{
    gMarioModelMgModelFile.Release();
    sJump3DMarioJumpAnimFile.Release();
    sJump3DMarioDoubleJump1AnimFile.Release();
    sJump3DMarioRollJumpAnimFile.Release();
    sJump3DMarioWallJumpAnimFile.Release();
    sJump3DMarioSdownAnimFile.Release();
    sJump3DMarioStruggleAnimFile.Release();
    sJump3DAnimJump = 0;
    sJump3DAnimDoubleJump1 = 0;
    sJump3DAnimWallJump = 0;
    sJump3DAnimSdown = 0;
    sJump3DAnimStruggle = 0;
}


/* Empty: the base constructor, the vptr store and the dExtAnmModel_c member
 * construction are all generated. */
dMgJump3DMario_c::dMgJump3DMario_c()
{
}

AnimFile sJump3DMarioJumpAnimFile(ASSET_JUMP_BCA);
AnimFile sJump3DMarioDoubleJump1AnimFile(ASSET_2JMP1_BCA);
AnimFile sJump3DMarioRollJumpAnimFile(ASSET_ROLL_JUMP_BCA);
AnimFile sJump3DMarioWallJumpAnimFile(ASSET_WJMP_BCA);
AnimFile sJump3DMarioSdownAnimFile(ASSET_SDOWN_BCA);
AnimFile sJump3DMarioStruggleAnimFile(ASSET_STRUGGLE_BCA);
ModelFileA gMarioModelMgModelFile(ASSET_MARIO_MODEL_MG_BMD);

/* The one sprite record Draw hands OAM::Render for the shadow; attr3 == 0xffff
   ends the list. */
OamAttr sJump3DMarkerOam[1] = {
    {0x00f8, 0x41f8, 0x001e, 0xffff},
};
