//cpp

#include "Particle__System.h"
#include "ParticleIds.h"
#include "mg_limits.h"

/* File ids of the models, animations and texture sequences loaded below. */
#define ASSET_MARIO_MODEL_MG_BMD 0x0216
#define TRMP2_BOUNCE_RATIO       0xb4b
#define TRMP2_SPAWN_SPREAD       0xc0
#define TRMP2_ANIM_WALL_JUMP     2 /* index into sTrmpBounceAnimTable */
#define TRMP2_CONTACT_LINE_A     2 /* mContact values: 1 is line B (compared as a bare 1), 2 line A, 3 a side wall */
#define TRMP2_CONTACT_WALL       3
#define TRMP2_RESPAWN_WAIT_FRAMES 60
#define TRMP2_STRUGGLE_FRAMES    40
#define TRMP2_NUM_POINTERS       5
#define TRMP2_POPUP_DY           0x20
#define ASSET_2JMP1_BCA          0x801d
#define ASSET_2JMP2_BCA          0x801e
#define ASSET_HANG_UP_BCA        0x8071
#define ASSET_JMPED_BCA          0x8077
#define ASSET_JUMP_BCA           0x8078
#define ASSET_ROLL_JUMP_BCA      0x808e
#define ASSET_ROLL_JUMP_END_BCA  0x808f
#define ASSET_SDOWN_BCA          0x8092
#define ASSET_STRUGGLE_BCA       0x80a4
#define ASSET_TRNED_BCA          0x80ab
#define ASSET_TURN_BCA           0x80ac
#define ASSET_WALK_BCA           0x80b4
#define ASSET_WJMP_BCA           0x80be

#pragma defer_codegen off
#include "types.h"
#include "nitro/fx/fx.h"
#include "common.h"
#include "decl_common.h"
#include "SharedFilePtr.h"
#include "dExtAnmModel_c.h"
#include "dExtFrameCtrl_c.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "math/Approach.h"
#include "LevelRng.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/hw/registers.h"
#include "nitro/gx/g3imm_light.h"
#include "Sound.h"
#include "dMgTrmpln2Mario_c.h"
#include "dMgTrmpln3DMario_c.h"
#include "TrmpItem.h"
#include "dMgTrmplnShared.h"
#include "MgCamera.h"
#include "sound_data.h"

/* Typed view of a pool entry at a char* byte offset. Only the pool walkers
 * below use it; every other function is a member of one of the two classes. */
#define MARIO2(p) ((dMgTrmpln2Mario_c *)(p))
#define MARIO3D(p) ((dMgTrmpln3DMario_c *)(p))

#define TRMP2_MARIO_SIZE      0xdc /* sizeof(dMgTrmpln2Mario_c) */
#define TRMP3D_MARIO_SIZE     0xd0 /* sizeof(dMgTrmpln3DMario_c) */
#define TRMP2_APPEAR_STAGGER  0x14 /* frames between one Mario appearing and the next */
#define TRMP2_MAX_MARIOS      3
#define TRMP_START_LIVES      3
#define TRMP_FOOTSTEP_FRAME_A 0xc  /* walk animation frames that play a footstep */
#define TRMP_FOOTSTEP_FRAME_B 0x18
#define TRMP_WALL_BUMP_FRAMES 5
#define TRMP_NUM_GOAL_SLOTS   6
#define TRMP_SCREEN_H         0xc0

/* The animation banks, loaded by the Load methods and released by the
 * destructors; the states select one through sTrmpBounceAnimTable. */
extern BCA_File *sTrmpAnimJump, *sTrmpAnimDoubleJump1, *sTrmpAnimWallJump, *sTrmpAnimHangUp,
    *sTrmpAnimRollJumpEnd, *sTrmpAnimWalk, *sTrmpAnimDoubleJump2, *sTrmpAnimJumpEnd, *sTrmpAnimTurn,
    *sTrmpAnimTurnEnd, *sTrmpAnimBounce, *sTrmpAnimStruggle, *sTrmpAnimSdown;
BCA_File **sTrmpBounceAnimTable[] = {&sTrmpAnimJump, &sTrmpAnimDoubleJump1, &sTrmpAnimWallJump};

/* A goal slot. Vector3(x, y, z) matches the first slot of each bank; the
 * other eleven store through an unsigned int*. Every slot registers one
 * destructor. ~TrmpGoal is not defined here. */
struct TrmpGoal {
    int x, y, z;
    TrmpGoal(int px, int py, int pz, int) {
        x = px;
        y = py;
        z = pz;
    }
    TrmpGoal(int px, int py, int pz) {
        unsigned int *p = (unsigned int *)this;
        p[0] = px;
        p[1] = py;
        p[2] = pz;
    }
    ~TrmpGoal();
};
typedef char TrmpGoal_size[sizeof(TrmpGoal) == 0xc ? 1 : -1];

extern ModelFileA sTrmpMarioModelFile;
extern AnimFile sTrmpMarioJumpAnimFile;
extern AnimFile sTrmpMarioDoubleJump1AnimFile;
extern AnimFile sTrmpMarioWallJumpAnimFile;
extern AnimFile sTrmpMarioHangUpAnimFile;
extern AnimFile sTrmpMarioRollJumpEndAnimFile;
extern AnimFile sTrmpMarioWalkAnimFile;
extern AnimFile sTrmpMarioDoubleJump2AnimFile;
extern AnimFile sTrmpMarioJumpEndAnimFile;
extern AnimFile sTrmpMarioTurnAnimFile;
extern AnimFile sTrmpMarioTurnEndAnimFile;
extern AnimFile sTrmpMarioRollJumpAnimFile;
extern AnimFile sTrmpMarioStruggleAnimFile;
extern AnimFile sTrmpMarioSdownAnimFile;

/* One declaration per symbol for the whole unit. The tuning words and pools
 * are defined at the bottom of this file. */
/* .data / .rodata owned by other units */
extern Vector3 gZeroVector3;
extern const VecFx32 sTrmp2MarioScale = {0x2000, 0x2000, 0x2000};
extern const VecFx32 sTrmp3DMarioScale = {0x2000, 0x2000, 0x2000};
extern MgCamera *sMgSubCamera;
extern const volatile int sTrmpRowBaseHeights[2];
extern short sTrmpGoalRow[];
extern int sTrmp2Lives;
extern int sTrmp3DLives;

/* module state, defined at the bottom of this file */
extern int sTrmp2MarioCount;
extern int sTrmp2MarioTarget;
extern char *sTrmp2Marios;
extern int sTrmp3DMarioCount;
extern char *sTrmp3DMarios;
extern int sTrmp2FallSpeed;
extern int sTrmp2GravityStep;
extern int sTrmp2DriftScale;
extern int sTrmp2RiseSpeedMax;
extern int sTrmpSpeedScale;
extern int sTrmp3DFallSpeed;
extern int sTrmp3DGravityStep;
extern int sTrmp3DJumpOffSpeed;
extern int sTrmp3DBounceScale;
extern int sTrmp3DHardBounceScale;
extern int sTrmpRowHeights[2];
extern int sTrmpComboCount;
extern int sTrmpMariosInPlay;
extern int sTrmpMariosOnLedges;
extern int sTrmpGoalSlotCursor;
extern int sTrmpItemHitsOff;
extern int sTrmp2MissTally;
extern int sTrmp2JumpOffSpeed;
extern void *sTrmpJumpers[];
extern void *sTrmp2MarioPtrs[];
extern int sTrmpAnyOnLedge[];

/* the goal-slot bank StateGoal walks; a run of separate 12-byte globals */
extern TrmpGoal sTrmpGoalSlots;

/* C callees owned by other units; no shared header declares them yet. */
void Sound_PlayBank1Panned(int bank, int id, int panX);
void Puff_Spawn(int x, int y);
void Puff_DrawAll();
void Puff_UpdateAll();
void TrmpFx_Spawn(int y, int combo);

Vector3 *dMgTrmpln2Mario_c::GetVelocity() {
    return &mVel;
}

/* Neither missed nor hidden: the drawn line only bounces a Mario in play. */
int dMgTrmpln2Mario_c::IsActive() {
    return mState != &dMgTrmpln2Mario_c::StateMissed && mState != &dMgTrmpln2Mario_c::StateHidden;
}

Vector3 *dMgTrmpln2Mario_c::GetPrevPos() {
    return &mPrevPos;
}

Vector3 *dMgTrmpln2Mario_c::GetPos() {
    return &mPos;
}

void dMgTrmpln2Mario_c::Render() {
    if (mVisible == 0)
        return;
    mAnmModel.Render((const Vector3 *)&sTrmp2MarioScale);
}

void dMgTrmpln2Mario_c::UpdateMatrix() {
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mRotY);
    mAnmModel.mat4x3 = gScratchMtx;
}

void dMgTrmpln2Mario_c::Update() {
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    if (mState != 0)
        (this->*mState)();
    ApplyGravity();
    fx32 v = FX_MUL(mBounceVy, TRMP2_BOUNCE_RATIO); /* mVel.y is compared with this fraction (about 0.706) of mBounceVy */
    if (mVel.y > v) {
        if (mAnmModel.file == sTrmpAnimBounce) {
            mParticleId = Particle::System::New(mParticleId, kPtclMgTrampolineTrail, mPos.x << 3,
                                                mPos.y << 3, mPos.z << 3, 0, 0);
        }
    }
    UpdateMatrix();
    mAnmModel.Advance();
}

void dMgTrmpln2Mario_c::ApplyGravity() {
    ApproachLinear(mVel.y, sTrmp2FallSpeed, mGravityStep);
    VEC_Add(&mPos, &mVel, &mPos);
}

void dMgTrmpln2Mario_c::StateKnockedOut() {
    if (mPos.y >= -FX32_CONST(288))
        return;
    mVel.y = 0;
    EnterHidden();
}

void dMgTrmpln2Mario_c::EnterByKind() {
    if (mState == &dMgTrmpln2Mario_c::StateHidden)
        return;
    if (mState == &dMgTrmpln2Mario_c::StateRespawnWait) {
        EnterHidden();
        return;
    }
    mGravityStep = FX32_CONST(0.0625);
    mVel.x = 0;
    mVel.y = FX32_CONST(2);
    D3D_PlaySeAtX(NCS_SE_MGS_MVFALL1, mPos.x);
    mAnmModel.SetAnim(sTrmpAnimStruggle, ANIM_LOOP, FX32_CONST(0.5), 0);
    mAnmModel.currFrame = 0;
    mState = &dMgTrmpln2Mario_c::StateKnockedOut;
}

void dMgTrmpln2Mario_c::StateBounce() {
    int v24;

    if (mVel.y <= 0) {
        EnterFall();
        return;
    }

    if (mAnmModel.file == sTrmpAnimBounce) {
        if (mAnmModel.WillHitFrame(TRMP_FOOTSTEP_FRAME_A) != 0 || mAnmModel.WillHitFrame(TRMP_FOOTSTEP_FRAME_B) != 0) {
            D3D_PlaySeAtX(NCS_SE_MGS_MJUMP1, mPos.x);
        }
    }

    Camera_ProjectToScreen16(sMgMainCamera, &mPos, mScreenPos);

    v24 = mPos.x;

    if ((v24 < -FX32_CONST(104) && mVel.x < 0) || (v24 > FX32_CONST(104) && mVel.x > 0)) {
        int v = v24;
        if (v < -FX32_CONST(144))
            v = -FX32_CONST(144);
        else if (v > FX32_CONST(144))
            v = FX32_CONST(144);
        mPos.x = v;

        if (mItemPushCount == 0 && ApproachLinear(mWallBumpTimer, TRMP_WALL_BUMP_FRAMES, 1) == 0) {
            int t;

            mAnim = TRMP2_ANIM_WALL_JUMP;
            mAnmModel.SetAnim(*sTrmpBounceAnimTable[mAnim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

            mAnmModel.currFrame = 0;
            Sound_PlayBank1Panned(0, mAnim, mPos.x);

            t = FX_MUL(-mVel.x, FX32_CONST(1.125));
            if (t < -FX32_CONST(1.25))
                t = -FX32_CONST(1.25);
            else if (t > FX32_CONST(1.25))
                t = FX32_CONST(1.25);
            mVel.x = t;

            mVel.y += FX_MUL(sTrmpSpeedScale, FX32_CONST(0.25));

            {
                int v40 = sTrmp2RiseSpeedMax;
                if (mVel.y <= v40)
                    v40 = mVel.y;
                mVel.y = v40;
            }
        } else {
            int t = FX_MUL(-mVel.x, FX32_CONST(0.9375));
            int v40;
            int hi;
            int lo;

            mVel.x = t;

            t = mPos.x;
            if (t < -FX32_CONST(104))
                t = -FX32_CONST(104);
            else if (t > FX32_CONST(104))
                t = FX32_CONST(104);
            mPos.x = t;

            hi = sTrmp2RiseSpeedMax;
            lo = sTrmp2FallSpeed;
            v40 = mVel.y;
            if (v40 < lo) {
                v40 = lo;
            } else {
                if (v40 <= hi)
                    hi = v40;
                v40 = hi;
            }
            mVel.y = v40;
        }
    } else if (mContact == TRMP2_CONTACT_WALL) {
        Clear();
        mVel.x *= -1;
    }

    {
        int v = mVel.x;
        if (v > DEG(45)) {
            ApproachLinear(mRotY, DEG(45), DEG(16.875));
        } else if (v < -DEG(45)) {
            ApproachLinear(mRotY, -DEG(45), DEG(16.875));
        } else {
            ApproachLinear(mRotY, (short)v, DEG(16.875));
        }
    }
}

void dMgTrmpln2Mario_c::BounceOffLineA() {
    Vector3 normal, intoNormal, bounce;
    int alongLine, lineHalfLength, dot, scale, fdivr, v, fx, cur;

    alongLine = mContactOffset;
    lineHalfLength = mContactHalfWidth;
    if (alongLine < 0)
        alongLine = -alongLine;
    {
        /* Kept (#821 r83): normal = mContactNormal and the three member copies
           move this body or a sibling BounceOffLine body. */
        Vector3 *src = &mContactNormal;
        normal.x = src->x;
        normal.y = src->y;
        normal.z = src->z;
    }

    dot = VEC_DotProduct(&mVel, &normal);
    scale = FX_MUL(dot, FX32_CONST(1.25));
    Vec3_MulScalar(&intoNormal, &normal, scale);
    VEC_Subtract(&mVel, &intoNormal, &mVel);

    fdivr = FX_Div(lineHalfLength, lineHalfLength + alongLine);
    scale = FX_MUL(sTrmp2RiseSpeedMax, fdivr);
    Vec3_MulScalar(&bounce, &normal, scale);
    VEC_Add(&mVel, &bounce, &mVel);

    v = mVel.x;
    if (v < -FX32_CONST(3))
        v = -FX32_CONST(3);
    else if (v > FX32_CONST(3))
        v = FX32_CONST(3);
    mVel.x = v;

    fx = FX_MUL(sTrmp2RiseSpeedMax, FX32_CONST(0.75));
    cur = mVel.y;
    if (cur >= fx)
        fx = cur;
    mVel.y = fx;

    mGravityStep = sTrmp2GravityStep;

    {
        Vector3_16 vec16;
        int y = normal.y;
        int z = normal.z;
        int x = normal.x;
        vec16.x = (s16)x;
        vec16.y = (s16)y;
        vec16.z = (s16)z;

        if (mState != &dMgTrmpln2Mario_c::StateAppearWait) {

            Particle::System::New(0, kPtclMgTrampolineBounceA, (mPos.x) << 3, (mPos.y) << 3,
                                  (mPos.z) << 3, (const Vector3_16f *)(&vec16), 0);
            Particle::System::New(0, kPtclMgTrampolineBounceB, (mPos.x) << 3, (mPos.y) << 3,
                                  (mPos.z) << 3, (const Vector3_16f *)(&vec16), 0);
            mParticleId = Particle::System::New(mParticleId, kPtclMgTrampolineTrail, (mPos.x) << 3,
                                                (mPos.y) << 3, (mPos.z) << 3, 0, 0);
        }
    }

    mBounceVy = mVel.y;
    Clear();
    mWallBumpTimer = 0;
    mAnmModel.SetAnim(sTrmpAnimBounce, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mAnmModel.currFrame = 0;
    Sound_PlayBank1Panned(0, NCS_SE_VO_JUMP_B0, mPos.x);
    D3D_PlaySeAtX(NCS_SE_MGS_MJUMP1, mPos.x);
    pad_68 = 0;
    mState = &dMgTrmpln2Mario_c::StateBounce;
    StateBounce();
}

void dMgTrmpln2Mario_c::StateWallBounce() {
    int v24;

    if (mVel.y <= 0) {
        EnterFall();
        return;
    }

    Camera_ProjectToScreen16(sMgMainCamera, &mPos, mScreenPos);

    v24 = mPos.x;

    if ((v24 < -FX32_CONST(104) && mVel.x < 0) || (v24 > FX32_CONST(104) && mVel.x > 0)) {
        int v = v24;
        if (v < -FX32_CONST(144))
            v = -FX32_CONST(144);
        else if (v > FX32_CONST(144))
            v = FX32_CONST(144);
        mPos.x = v;

        if (mItemPushCount == 0 && ApproachLinear(mWallBumpTimer, TRMP_WALL_BUMP_FRAMES, 1) == 0) {
            int t = FX_MUL(-mVel.x, FX32_CONST(1.125));
            int v40;

            if (t < -FX32_CONST(1.25))
                t = -FX32_CONST(1.25);
            else if (t > FX32_CONST(1.25))
                t = FX32_CONST(1.25);
            mVel.x = t;

            mVel.y += FX_MUL(sTrmpSpeedScale, FX32_CONST(0.25));

            v40 = sTrmp2RiseSpeedMax;
            if (mVel.y <= v40)
                v40 = mVel.y;
            mVel.y = v40;

            mAnim = TRMP2_ANIM_WALL_JUMP;
            mAnmModel.SetAnim(*sTrmpBounceAnimTable[mAnim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

            mAnmModel.currFrame = 0;
            Sound_PlayBank1Panned(0, mAnim, mPos.x);
        } else {
            int t = FX_MUL(-mVel.x, FX32_CONST(0.9375));
            int pos;
            int hi;
            int lo;
            int v40;

            mVel.x = t;

            pos = mPos.x;
            if (pos < -FX32_CONST(104))
                pos = -FX32_CONST(104);
            else if (pos > FX32_CONST(104))
                pos = FX32_CONST(104);
            mPos.x = pos;

            hi = sTrmp2RiseSpeedMax;
            lo = sTrmp2FallSpeed;
            v40 = mVel.y;
            if (v40 < lo) {
                v40 = lo;
            } else {
                if (v40 <= hi)
                    hi = v40;
                v40 = hi;
            }
            mVel.y = v40;
        }
    } else if (mContact == TRMP2_CONTACT_WALL) {
        Clear();
        mVel.x *= -1;
    }

    {
        int v = mVel.x;
        if (v > DEG(45)) {
            ApproachLinear(mRotY, DEG(45), DEG(16.875));
        } else if (v < -DEG(45)) {
            ApproachLinear(mRotY, -DEG(45), DEG(16.875));
        } else {
            ApproachLinear(mRotY, (short)v, DEG(16.875));
        }
    }
}

void dMgTrmpln2Mario_c::BounceOffLineB() {
    Vector3 normal;
    Vector3 intoNormal;
    Vector3 bounce;
    int alongLine;
    int lineHalfLength;
    int dot;
    int scale;
    int fdivr;
    int vx;

    alongLine = mContactOffset;
    lineHalfLength = mContactHalfWidth;
    if (alongLine < 0)
        alongLine = -alongLine;
    {
        /* Kept (#821 r83): normal = mContactNormal and the three member copies
           move this body or a sibling BounceOffLine body. */
        Vector3 *src = &mContactNormal;
        normal.x = src->x;
        normal.y = src->y;
        normal.z = src->z;
    }

    dot = VEC_DotProduct(&mVel, &normal);
    scale = FX_MUL(dot, FX32_CONST(1.125));
    Vec3_MulScalar(&intoNormal, &normal, scale);
    VEC_Subtract(&mVel, &intoNormal, &mVel);

    fdivr = FX_Div(lineHalfLength, lineHalfLength + alongLine);
    scale = FX_MUL(sTrmpSpeedScale, fdivr);
    Vec3_MulScalar(&bounce, &normal, scale);
    VEC_Add(&mVel, &bounce, &mVel);

    vx = mVel.x;
    if (vx < -FX32_CONST(2.5))
        vx = -FX32_CONST(2.5);
    else if (vx > FX32_CONST(2.5))
        vx = FX32_CONST(2.5);
    mVel.x = vx;

    {
        int fx = FX_MUL(sTrmpSpeedScale, FX32_CONST(0.375));
        int cur = mVel.y;
        if (cur >= fx)
            fx = cur;
        mVel.y = fx;
    }

    mGravityStep = sTrmp2GravityStep;
    Clear();

    mWallBumpTimer = 0;
    if (mAnim != 0) {
        mAnim = 0;
    } else {
        mAnim = 1;
    }

    mAnmModel.SetAnim(*sTrmpBounceAnimTable[mAnim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

    mAnmModel.currFrame = 0;
    Sound_PlayBank1Panned(0, mAnim, mPos.x);

    mState = &dMgTrmpln2Mario_c::StateWallBounce;
    StateWallBounce();
}

void dMgTrmpln2Mario_c::EnterBounce() {
    mGravityStep = sTrmp2GravityStep;
    mVel.y = FX_MUL(sTrmpSpeedScale, FX32_CONST(0.75));
    mBounceVy = mVel.y;
    Clear();
    mWallBumpTimer = 0;
    mAnim = 0;
    mAnmModel.SetAnim(sTrmpAnimBounce, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mAnmModel.currFrame = 0;
    D3D_PlaySeAtX(NCS_SE_MGH_YAHHA, mPos.x);
    D3D_PlaySeAtX(NCS_SE_MGS_MJUMP1, mPos.x);
    pad_68 = 0;
    mState = &dMgTrmpln2Mario_c::StateBounce;
    StateBounce();
}

void dMgTrmpln2Mario_c::StateRespawnWait() {
    fx32 r;
    int tbl;
    mTimer -= 1;
    if (mTimer == 0) {
        mPos.y = FX32_CONST(256);
        r = RAND_FX();
        mPos.x = (r - FX32_CONST(0.5)) * TRMP2_SPAWN_SPREAD; /* x: random spread of +/-96 px */
        mVel.y = 0;
        tbl = sTrmp2DriftScale;
        r = RAND_FX();
        mVel.x = FX_MUL((r - FX32_CONST(0.5)) << 1, tbl);
        mAnmModel.SetAnim(sTrmpAnimWallJump, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
        mPrevPos.x = mPos.x;
        mPrevPos.y = mPos.y;
        mPrevPos.z = mPos.z;
        EnterFall();
    } else {
        mPos.y = FX32_CONST(256);
        mVel.y = 0;
    }
}

void dMgTrmpln2Mario_c::EnterRespawnWait() {
    mTimer = TRMP2_RESPAWN_WAIT_FRAMES;
    mPos.y = FX32_CONST(256);
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    mVel.y = 0;
    mAnmModel.SetAnim(sTrmpAnimWallJump, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mState = &dMgTrmpln2Mario_c::StateRespawnWait;
}

    /* `mTimer = mTimer - 1` comes out 4 bytes short; the decrement matches. */
void dMgTrmpln2Mario_c::StateMissed() {
    /* `mTimer = mTimer - 1` comes out 4 bytes short; the decrement matches. */
    mTimer--;
    if (mTimer == 0) {
        Puff_Spawn(mScreenPos[0], TRMP_SCREEN_H);
        sTrmp2MissTally = sTrmp2MissTally - 1;
        ApproachLinear(sTrmp2Lives, 0, 1);
        Sound::PlayBank2_2D(NCS_SE_MGM_HERU_MARIO);
        Clear();
        mWallBumpTimer = 0;
        EnterRespawnWait();
    } else {
        int v = mVel.x;
        mVel.x = FX_MUL(v, FX32_CONST(0.75));
        int x = mPos.x;
        if (x < -FX32_CONST(108))
            mPos.x = -FX32_CONST(108);
        else if (x > FX32_CONST(108))
            mPos.x = FX32_CONST(108);
    }
}

void dMgTrmpln2Mario_c::EnterMissed() {
    if (sTrmp2Lives > 1)
        D3D_PlaySeAtX(NCS_SE_MGS_MVFALL2, mPos.x);
    else
        Sound::PlayBank2_2D(NCS_SE_MGS_MVFALL1);
    mAnmModel.SetAnim(sTrmpAnimStruggle, ANIM_LOOP, FX32_CONST(0.5), 0);
    mTimer = TRMP2_STRUGGLE_FRAMES;
    mState = &dMgTrmpln2Mario_c::StateMissed;
}

void dMgTrmpln2Mario_c::StateFall() {
    u16 state = mContact;
    int v24;

    if (state == 1) {
        BounceOffLineB();
        return;
    }
    if (state == TRMP2_CONTACT_LINE_A) {
        BounceOffLineA();
        return;
    }

    Camera_ProjectToScreen16(sMgMainCamera, &mPos, mScreenPos);

    v24 = mPos.x;

    if ((v24 < -FX32_CONST(104) && mVel.x < 0) || (v24 > FX32_CONST(104) && mVel.x > 0)) {
        int v = v24;
        if (v < -FX32_CONST(144))
            v = -FX32_CONST(144);
        else if (v > FX32_CONST(144))
            v = FX32_CONST(144);
        mPos.x = v;

        mVel.x *= -1;

        if (mVel.y > -FX32_CONST(0.5)) {
            if (mItemPushCount == 0 && ApproachLinear(mWallBumpTimer, TRMP_WALL_BUMP_FRAMES, 1) == 0) {
                mVel.y = FX32_CONST(0.5);
                mAnim = TRMP2_ANIM_WALL_JUMP;
                mAnmModel.SetAnim(*sTrmpBounceAnimTable[mAnim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

                mAnmModel.currFrame = 0;
                Sound_PlayBank1Panned(0, mAnim, mPos.x);

                mState = &dMgTrmpln2Mario_c::StateWallBounce;
                return;
            } else {
                int t = FX_MUL(-mVel.x, FX32_CONST(0.9375));
                int pos;

                mVel.x = t;

                pos = mPos.x;
                if (pos < -FX32_CONST(104))
                    pos = -FX32_CONST(104);
                else if (pos > FX32_CONST(104))
                    pos = FX32_CONST(104);
                mPos.x = pos;
            }
        }
    } else if (mContact == TRMP2_CONTACT_WALL) {
        Clear();
        mVel.x *= -1;
    }

    {
        int v = mVel.x;
        if (v > DEG(45)) {
            ApproachLinear(mRotY, DEG(45), DEG(16.875));
        } else if (v < -DEG(45)) {
            ApproachLinear(mRotY, -DEG(45), DEG(16.875));
        } else {
            ApproachLinear(mRotY, (short)v, DEG(16.875));
        }
    }

    if (mPos.y >= -FX32_CONST(200))
        return;

    EnterMissed();
}

void dMgTrmpln2Mario_c::EnterFall() {
    mState = &dMgTrmpln2Mario_c::StateFall;
    StateFall();
}

void dMgTrmpln2Mario_c::StateAppearWait() {
    if (ApproachLinear2(mTimer, 0, 1) == 0) {
        mPos.y = 0;
        return;
    }
    mPos.y = 0;
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    mVisible = 1;
    EnterBounce();
}

void dMgTrmpln2Mario_c::EnterAppearWait(short v) {
    mTimer = v;
    mGravityStep = 0;
    mState = &dMgTrmpln2Mario_c::StateAppearWait;
}

void dMgTrmpln2Mario_c::StateHidden() {
    mPos.y = 0;
}

void dMgTrmpln2Mario_c::EnterHidden() {
    mVisible = 0;
    mPos.y = 0;
    mPos.x = 0;
    mPos.z = 0;
    mVel.x = gZeroVector3.x;
    mVel.y = gZeroVector3.y;
    mVel.z = gZeroVector3.z;
    mGravityStep = 0;
    mWallBumpTimer = 0;
    mAnmModel.SetAnim(sTrmpAnimWalk, ANIM_LOOP, FX32_CONST(0.5), 0);
    mState = &dMgTrmpln2Mario_c::StateHidden;
}

int dMgTrmpln2Mario_c::Load() {
    BMD_File *f;
    int ret;

    f = dExtSimpleModel_c::LoadFile(sTrmpMarioModelFile);
    sTrmpAnimJump = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioJumpAnimFile);
    sTrmpAnimDoubleJump1 = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioDoubleJump1AnimFile);
    sTrmpAnimWallJump = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioWallJumpAnimFile);
    sTrmpAnimHangUp = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioHangUpAnimFile);
    sTrmpAnimRollJumpEnd = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioRollJumpEndAnimFile);
    sTrmpAnimWalk = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioWalkAnimFile);
    sTrmpAnimDoubleJump2 = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioDoubleJump2AnimFile);
    sTrmpAnimJumpEnd = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioJumpEndAnimFile);
    sTrmpAnimTurn = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioTurnAnimFile);
    sTrmpAnimTurnEnd = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioTurnEndAnimFile);
    sTrmpAnimBounce = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioRollJumpAnimFile);
    sTrmpAnimStruggle = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioStruggleAnimFile);
    sTrmpAnimSdown = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioSdownAnimFile);
    ret = mAnmModel.SetFile(f, 1, -1);
    mAnim = 0;
    if (sMgMainCamera != 0)
        Camera_ProjectToScreen16(sMgMainCamera, &mPos, mScreenPos);
    mGravityStep = 0;
    mAnmModel.SetDiffuseColor(GX_RGB(31, 31, 28));
    mAnmModel.SetAmbientColor(GX_RGB(18, 18, 15));
    EnterHidden();
    return ret;
}

/* mAnmModel, then the ring and base adapters (each storing its own vptr
   back), run after the body. */
dMgTrmpln2Mario_c::~dMgTrmpln2Mario_c() {
    sTrmpMarioModelFile.Release();
    sTrmpMarioJumpAnimFile.Release();
    sTrmpMarioDoubleJump1AnimFile.Release();
    sTrmpMarioWallJumpAnimFile.Release();
    sTrmpMarioHangUpAnimFile.Release();
    sTrmpMarioRollJumpEndAnimFile.Release();
    sTrmpMarioWalkAnimFile.Release();
    sTrmpMarioDoubleJump2AnimFile.Release();
    sTrmpMarioJumpEndAnimFile.Release();
    sTrmpMarioTurnAnimFile.Release();
    sTrmpMarioTurnEndAnimFile.Release();
    sTrmpMarioRollJumpAnimFile.Release();
    sTrmpMarioStruggleAnimFile.Release();
    sTrmpMarioSdownAnimFile.Release();
    sTrmpAnimJump = 0;
    sTrmpAnimDoubleJump1 = 0;
    sTrmpAnimWallJump = 0;
    sTrmpAnimHangUp = 0;
    sTrmpAnimRollJumpEnd = 0;
    sTrmpAnimWalk = 0;
    sTrmpAnimDoubleJump2 = 0;
    sTrmpAnimJumpEnd = 0;
    sTrmpAnimTurn = 0;
    sTrmpAnimTurnEnd = 0;
    sTrmpAnimBounce = 0;
    sTrmpAnimStruggle = 0;
    sTrmpAnimSdown = 0;
}

/* The ring adapter base and mAnmModel are constructed before the (empty)
   body. The ROM symbol for this constructor was misfiled as
   _ZN7daPly_c29TryExitCharacterDoorWithIntroEv; it stores the
   _ZTV17dMgTrmpln2Mario_c vptr and builds a dExtAnmModel_c at +0x78, so it
   is this class's C1, not a daPly_c method. */
dMgTrmpln2Mario_c::dMgTrmpln2Mario_c() {}

int Trmp2Mario_Hide(void) {
    int i;
    for (i = 0; i < sTrmp2MarioCount; i++) {
        if (MARIO2(sTrmp2Marios)[i].mState != &dMgTrmpln2Mario_c::StateHidden)
            return 0;
    }
    return 1;
}

void Trmp2Mario_EnterAll(void) {
    int i, n, off;
    n = sTrmp2MarioCount;
    sTrmp2GravityStep = FX32_CONST(0.0625);
    sTrmp2FallSpeed = -FX32_CONST(4.5);
    sTrmpItemHitsOff = 1;

    i = 0;
    if (n > 0) {
        off = 0;
        do {
            ((dMgTrmpln2Mario_c *)(sTrmp2Marios + off))->EnterByKind();
            ((dMgTrmpln2Mario_c *)(sTrmp2Marios + off))->UpdateMatrix();
            n = sTrmp2MarioCount;
            i++;
            off += TRMP2_MARIO_SIZE;
        } while (i < n);
    }
}

void Trmp2Mario_MoveToStart(void) {
    int i;

    ApproachLinear(sTrmp2MarioCount, sTrmp2MarioTarget, 1);
    for (i = 0; i < sTrmp2MarioCount; i++) {
        if (MARIO2(sTrmp2Marios)[i].mState == &dMgTrmpln2Mario_c::StateHidden) {
            MARIO2(sTrmp2Marios)[i].EnterAppearWait((short)(i * TRMP2_APPEAR_STAGGER));
            MARIO2(sTrmp2Marios)[i].mPos.x = 0;
            MARIO2(sTrmp2Marios)[i].mVel.x = FX_MUL(sTrmp2DriftScale, (i << 11) - FX32_CONST(1));
            MARIO2(sTrmp2Marios)[i].UpdateMatrix();
            return;
        }
    }
}

void Trmp2Mario_PlaceAtStart(void) {
    int n;
    int i;
    n = sTrmp2MarioCount;
    if (n > TRMP2_MAX_MARIOS)
        n = TRMP2_MAX_MARIOS;
    for (i = 0; i < n; i++) {
        ((dMgTrmpln2Mario_c *)(sTrmp2Marios + i * TRMP2_MARIO_SIZE))->EnterAppearWait((short)(i * TRMP2_APPEAR_STAGGER));
        MARIO2(sTrmp2Marios + i * FX32_CONST(0.0537109375))->mPos.x = i * FX32_CONST(16) - FX32_CONST(32);
        MARIO2(sTrmp2Marios + i * FX32_CONST(0.0537109375))->mVel.x = FX_MUL(sTrmp2DriftScale, i * FX32_CONST(0.5) - FX32_CONST(1));
        ((dMgTrmpln2Mario_c *)(sTrmp2Marios + i * TRMP2_MARIO_SIZE))->UpdateMatrix();
    }
}

void Trmp2Mario_DrawAll(void) {
    Vector3 v;
    Vector3 w;
    int i, n, off;
    v.x = 0;
    v.y = 0;
    v.z = -FX32_CONST(0.998);
    Vec3_RotateX(&v, -DEG(45));
    Vec3_RotateY(&v, -DEG(67.5));
    G3_LightVector(GX_LIGHTID_0, v.x, v.y, v.z);
    w.x = 0;
    w.y = 0;
    w.z = -FX32_CONST(0.998);
    Vec3_RotateX(&w, -DEG(45));
    G3_LightVector(GX_LIGHTID_1, w.x, w.y, w.z);
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));

    n = sTrmp2MarioCount;
    i = 0;
    if (n > 0) {
        off = 0;
        do {
            ((dMgTrmpln2Mario_c *)(sTrmp2Marios + off))->Render();
            n = sTrmp2MarioCount;
            i++;
            off += TRMP2_MARIO_SIZE;
        } while (i < n);
    }
    Puff_DrawAll();
}

/* Module-level update step; not a class method. */
void Trmp2Mario_UpdateAll(void) {
    int i = 0;
    if (sTrmp2MarioCount > 0) {
        int off = 0;
        do {
            ((dMgTrmpln2Mario_c *)(sTrmp2Marios + off))->Update();
            TrmpItem::UpdateWithJumper((TrampolineObjectCallbacks *)(sTrmp2Marios + off), i);
            i++;
            off += TRMP2_MARIO_SIZE;
        } while (i < sTrmp2MarioCount);
    }
    Puff_UpdateAll();
}

void Trmp2Mario_ResetAll(u32) {
    int i;
    int off;
    Trmp2Mario_SetTuning(FX32_CONST(1));
    sTrmp2Lives = TRMP_START_LIVES;
    sTrmp2MissTally = 0;
    sTrmpItemHitsOff = 0;
    if (sTrmp2MarioTarget > 0) {
        i = 0;
        off = 0;
        do {
            ((dMgTrmpln2Mario_c *)(sTrmp2Marios + off))->EnterHidden();
            ((dMgTrmpln2Mario_c *)(sTrmp2Marios + off))->UpdateMatrix();
            i++;
            off += TRMP2_MARIO_SIZE;
        } while (i < sTrmp2MarioTarget);
    }
    Puff_ClearAll(0, 0);
}

void Trmp2Mario_SetTuning(int a) {
    int v;
    if (a > FX32_CONST(2.5))
        a = FX32_CONST(2.5);
    v = FX_Sqrt(a);
    sTrmp2FallSpeed = FX_MUL(v, -FX32_CONST(1.75));
    sTrmp2GravityStep = FX_MUL(a, FX32_CONST(0.046875));
    sTrmp2JumpOffSpeed = FX_MUL(v, FX32_CONST(0.875));
    sTrmpSpeedScale = FX_MUL(v, FX32_CONST(5.5));
    sTrmp2RiseSpeedMax = FX_MUL(v, FX32_CONST(6));
    sTrmp2DriftScale = FX_MUL(v, FX32_CONST(0.09375));
}

int Trmp2Mario_InitPool(void *base, int n) {
    int i;
    int off;

    sTrmp2MarioCount = n;
    sTrmp2MarioTarget = n;
    sTrmp2Marios = (char *)base;

    i = 0;
    if (i < n) {
        off = i;
        do {
            char *p;
            if (((dMgTrmpln2Mario_c *)(sTrmp2Marios + off))->Load() == 0)
                return 0;
            p = sTrmp2Marios + off;
            if (i < TRMP2_NUM_POINTERS)
                sTrmpJumpers[i] = p;
            if (i < TRMP2_NUM_POINTERS)
                sTrmp2MarioPtrs[i] = p;
            off = off + TRMP2_MARIO_SIZE;
            n = sTrmp2MarioCount;
            i++;
        } while (i < n);
    }
    return 1;
}

Vector3 *dMgTrmpln3DMario_c::GetVelocity() {
    return &mVel;
}

/* Anything but missed: the drawn line only bounces a Mario in play. */
int dMgTrmpln3DMario_c::IsActive() {
    return mState != &dMgTrmpln3DMario_c::StateMissed;
}

Vector3 *dMgTrmpln3DMario_c::GetPrevPos() {
    return &mPrevPos;
}

Vector3 *dMgTrmpln3DMario_c::GetPos() {
    return &mPos;
}

void dMgTrmpln3DMario_c::Render() {
    mAnmModel.Render((const Vector3 *)&sTrmp3DMarioScale);
}

void dMgTrmpln3DMario_c::UpdateMatrix() {
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mRotY);
    mAnmModel.mat4x3 = gScratchMtx;
}

void dMgTrmpln3DMario_c::Update() {
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    if (mState != 0)
        (this->*mState)();
    ApplyGravity();
    fx32 v = FX_MUL(mBounceVy, TRMP2_BOUNCE_RATIO); /* mVel.y is compared with this fraction (about 0.706) of mBounceVy */
    if (mVel.y > v) {
        if (mAnmModel.file == sTrmpAnimBounce) {
            mParticleId = Particle::System::New(mParticleId, kPtclMgTrampolineTrail, mPos.x << 3,
                                                mPos.y << 3, mPos.z << 3, 0, 0);
        }
    }
    UpdateMatrix();
    mAnmModel.Advance();
}

void dMgTrmpln3DMario_c::ApplyGravity() {
    ApproachLinear(mVel.y, sTrmp3DFallSpeed, mGravityStep);
    VEC_Add(&mPos, &mVel, &mPos);
}

void dMgTrmpln3DMario_c::StateKnockedOut() {
    if (mPos.y >= -FX32_CONST(288))
        return;
    mVel.y = 0;
    EnterOffstage();
}

void dMgTrmpln3DMario_c::EnterByKind() {
    if (mState == &dMgTrmpln3DMario_c::StateOffstage)
        return;
    if (mState == &dMgTrmpln3DMario_c::StateGoal)
        return;
    mGravityStep = FX32_CONST(0.0625);
    mVel.x = 0;
    mVel.y = FX32_CONST(2);
    Sound::PlayBank2_2D(NCS_SE_MGS_MVFALL1);
    mAnmModel.SetAnim(sTrmpAnimStruggle, ANIM_LOOP, FX32_CONST(0.5), 0);
    mAnmModel.currFrame = 0;
    mState = &dMgTrmpln3DMario_c::StateKnockedOut;
}

void dMgTrmpln3DMario_c::StateGoal() {
    int va, vb;
    short idx;
    int lim;
    int u;
    int i;

    idx = mHeightRow;
    lim = sTrmpRowHeights[idx];
    if (mPos.y <= lim) {
        mPos.y = lim;
        mVel.y = 0;
    }

    if (mAnmModel.file == sTrmpAnimRollJumpEnd) {
        UpdateAngle(mRotY, 0, 2, DEG(22.5)); /* divisor 2, at most 22.5 deg per frame */
        if (mAnmModel.Finished() == 0)
            return;
        mAnmModel.SetAnim(sTrmpAnimWalk, ANIM_LOOP, FX32_CONST(0.5), 0);
        return;
    }

    if (mPos.x > 0) {
        ApproachLinear(mVel.x, FX32_CONST(4), FX32_CONST(0.5));
        ApproachLinear2(mRotY, DEG(90), DEG(22.5));
    } else {
        ApproachLinear(mVel.x, -FX32_CONST(4), FX32_CONST(0.5));
        ApproachLinear2(mRotY, -DEG(90), DEG(22.5));
    }

    u = mPos.x;
    if (u <= FX32_CONST(144) && u >= -FX32_CONST(144))
        return;

    PlayBank2AtScreenX(NCS_SE_MGS_GOLSTA, FX32_CONST(256));
    ApproachLinear(sTrmpComboCount, MG_COUNTER_MAX, 1);
    sTrmpMariosInPlay -= 1;
    sTrmpMariosOnLedges -= 1;

    if (mPos.y > 0) {
        Camera_ProjectToScreen(sMgSubCamera, &mPos, &va, &vb);
        vb = vb - (Mg_GetTopScreenYOffset() + TRMP_SCREEN_H);
    } else {
        Camera_ProjectToScreen(sMgMainCamera, &mPos, &va, &vb);
    }
    vb -= TRMP2_POPUP_DY; /* the combo popup starts this many px above the Mario */
    TrmpFx_Spawn(vb << 12, (short)sTrmpComboCount);

    sTrmpGoalSlotCursor += 1;
    if (sTrmpGoalSlotCursor >= TRMP_NUM_GOAL_SLOTS)
        sTrmpGoalSlotCursor = 0;

    i = sTrmpGoalSlotCursor;
    {
        TrmpGoal *p = &sTrmpGoalSlots + i;
        mPos.x = p->x;
        mPos.y = p->y;
        mPos.z = p->z;
    }
    mVel.x = gZeroVector3.x;
    mVel.y = gZeroVector3.y;
    mVel.z = gZeroVector3.z;

    EnterOffstage();
}

void dMgTrmpln3DMario_c::EnterGoal() {
    mPos.y = sTrmpRowHeights[mHeightRow];
    mVel.x = 0;
    mVel.y = 0;
    Sound_PlayBank1Panned(0, NCS_SE_VO_LAND_H, mPos.x);
    mAnmModel.SetAnim(sTrmpAnimRollJumpEnd, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    sTrmpMariosOnLedges = sTrmpMariosOnLedges + 1;
    mState = &dMgTrmpln3DMario_c::StateGoal;
    StateGoal();
}

void dMgTrmpln3DMario_c::StateLand() {
    ApproachLinear(mPos.y, sTrmpRowHeights[mHeightRow], FX32_CONST(4));
    if (mPos.x > 0)
        ApproachLinear(mRotY, DEG(90), DEG(22.5));
    else
        ApproachLinear(mRotY, -DEG(90), DEG(22.5));
    mVel.x = 0;
    mVel.y = 0;
    if (mAnmModel.file != sTrmpAnimHangUp)
        return;
    if (mAnmModel.Finished() == 0)
        return;
    if (mHeightRow == sTrmpGoalRow[0])
        EnterGoal();
    else
        EnterOnLedge();
}

void dMgTrmpln3DMario_c::EnterLand() {
    mVel.x = gZeroVector3.x;
    mVel.y = gZeroVector3.y;
    mVel.z = gZeroVector3.z;
    mAnmModel.SetAnim(sTrmpAnimHangUp, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    Sound_PlayBank1Panned(0, NCS_SE_VO_CLIMB, mPos.x);
    mState = &dMgTrmpln3DMario_c::StateLand;
    mPos.y += FX32_CONST(32);
    StateLand();
}

void dMgTrmpln3DMario_c::StateFallToLedge() {
    int v = mPos.x;
    if (v > 0) {
        short idx = mHeightRow;
        int cur = mPos.y;
        int *d = sTrmpRowHeights;
        if (cur <= d[idx]) {
            if (idx == sTrmpGoalRow[0]) {
                EnterGoal();
            } else {
                EnterOnLedge();
            }
            D3D_PlaySeAtX(NCS_SE_MGS_MLAND, mPos.x);
        } else {
            int lim = d[1] + FX32_CONST(48);
            if ((cur >= lim) && (idx == 1)) {
                mPos.y = lim;
            }
        }
    } else {
        if ((mPos.y) <= sTrmpRowHeights[0]) {
            D3D_PlaySeAtX(NCS_SE_MGS_MLAND, v);
            EnterOnGround();
            return;
        }
    }
    {
        int w = mPos.x;
        if (w > FX32_CONST(112)) {
            mPos.x = FX32_CONST(112);
            mVel.x = 0;
            return;
        }
        if (w < (-FX32_CONST(112))) {
            mPos.x = -FX32_CONST(112);
            mVel.x = 0;
        }
    }
}

void dMgTrmpln3DMario_c::EnterFallToLedge() {
    mState = &dMgTrmpln3DMario_c::StateFallToLedge;
    StateFallToLedge();
}

void dMgTrmpln3DMario_c::StateHardBounce() {
    int v;

    if (mVel.y <= 0) {
        EnterFall();
        return;
    }

    if (mAnmModel.file == sTrmpAnimBounce) {
        if (mAnmModel.WillHitFrame(TRMP_FOOTSTEP_FRAME_A) || mAnmModel.WillHitFrame(TRMP_FOOTSTEP_FRAME_B)) {
            D3D_PlaySeAtX(NCS_SE_MGS_MJUMP1, mPos.x);
        }
    }

    Camera_ProjectToScreen16(sMgMainCamera, &mPos, mScreenPos);

    v = mPos.x;

    if ((v < -FX32_CONST(92) && mVel.x < 0) || (v > FX32_CONST(92) && mVel.x > 0)) {
        int f0 = sTrmpRowHeights[0];
        int p = mPos.y;

        if (p > f0) {
            mHeightRow = 0;
            EnterFallToLedge();
            return;
        }

        f0 -= FX32_CONST(32);
        if (p > f0) {
            if (v > 0) {
                mHeightRow = 0;
                EnterLand();
                return;
            }
        } else if (v > 0) {
            int f1 = sTrmpRowHeights[1];

            if (p < f1 + FX32_CONST(48)) {
                if (p > f1) {
                    mHeightRow = 1;
                    EnterFallToLedge();
                    return;
                }

                f1 -= FX32_CONST(32);
                if (p > f1) {
                    mHeightRow = 1;
                    EnterLand();
                    return;
                }
            }
        }

        if (mVel.y > 0) {
            mAnim = TRMP2_ANIM_WALL_JUMP;
            mAnmModel.SetAnim(*sTrmpBounceAnimTable[mAnim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

            mAnmModel.currFrame = 0;
            Sound_PlayBank1Panned(0, mAnim, mPos.x);
        }

        PlayBank2AtScreenX(NCS_SE_MGS_MCLASH, mPos.x + FX32_CONST(128));
        mVel.x *= -1;
    } else if (mContact == TRMP2_CONTACT_WALL) {
        Clear();
        mVel.x *= -1;
    }

    {
        int r = mVel.x;
        if (r > DEG(90)) {
            ApproachLinear(mRotY, DEG(135), DEG(16.875));
        } else if (r < -DEG(90)) {
            ApproachLinear(mRotY, -DEG(135), DEG(16.875));
        } else {
            ApproachLinear(mRotY, (short)r, DEG(16.875));
        }
    }
}

void dMgTrmpln3DMario_c::BounceOffLineA() {
    Vector3 normal;
    Vector3 intoNormal;
    Vector3 bounce;
    int alongLine;
    int lineHalfLength;
    int dot;
    int scale;
    int fdivr;

    alongLine = mContactOffset;
    lineHalfLength = mContactHalfWidth;
    if (alongLine < 0)
        alongLine = -alongLine;
    {
        /* Kept (#821 r83): normal = mContactNormal and the three member copies
           move this body or a sibling BounceOffLine body. */
        Vector3 *src = &mContactNormal;
        normal.x = src->x;
        normal.y = src->y;
        normal.z = src->z;
    }

    dot = VEC_DotProduct(&mVel, &normal);
    scale = FX_MUL(dot, FX32_CONST(1.25));
    Vec3_MulScalar(&intoNormal, &normal, scale);
    VEC_Subtract(&mVel, &intoNormal, &mVel);

    fdivr = FX_Div(lineHalfLength, lineHalfLength + alongLine);

    mGravityStep = sTrmp3DGravityStep;

    {
        Vector3_16 v;
        v.x = (s16)normal.x;
        v.y = (s16)normal.y;
        v.z = (s16)normal.z;

        Particle::System::New(0, kPtclMgTrampolineBounceA, mPos.x << 3, mPos.y << 3, mPos.z << 3,
                              (const Vector3_16f *)(&v), 0);
        Particle::System::New(0, kPtclMgTrampolineBounceB, mPos.x << 3, mPos.y << 3, mPos.z << 3,
                              (const Vector3_16f *)(&v), 0);
    }

    mParticleId = Particle::System::New(mParticleId, kPtclMgTrampolineTrail, mPos.x << 3,
                                        mPos.y << 3, mPos.z << 3, 0, 0);

    scale = FX_MUL(sTrmp3DHardBounceScale, fdivr);
    Vec3_MulScalar(&bounce, &normal, scale);
    VEC_Add(&mVel, &bounce, &mVel);

    {
        int v = mVel.x;
        if (v < -FX32_CONST(1))
            v = -FX32_CONST(1);
        else if (v > FX32_CONST(1))
            v = FX32_CONST(1);
        mVel.x = v;
    }

    {
        int half = sTrmp3DHardBounceScale >> 1;
        int cur = mVel.y;
        if (cur >= half)
            half = cur;
        mVel.y = half;
    }

    mBounceVy = mVel.y;
    Clear();

    if (mAnim != 0) {
        mAnim = 0;
    } else {
        mAnim = 1;
    }

    mAnmModel.SetAnim(sTrmpAnimBounce, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

    mAnmModel.currFrame = 0;
    Sound_PlayBank1Panned(0, NCS_SE_VO_JUMP_B0, mPos.x);

    D3D_PlaySeAtX(NCS_SE_MGS_MJUMP1, mPos.x);

    pad_5c = 0;
    mState = &dMgTrmpln3DMario_c::StateHardBounce;
    StateHardBounce();
}

void dMgTrmpln3DMario_c::StateBounce() {
    int v;

    if (mVel.y <= 0) {
        EnterFall();
        return;
    }

    Camera_ProjectToScreen16(sMgMainCamera, &mPos, mScreenPos);

    v = mPos.x;

    if ((v < -FX32_CONST(92) && mVel.x < 0) || (v > FX32_CONST(92) && mVel.x > 0)) {
        int f0 = sTrmpRowHeights[0];
        int p = mPos.y;

        if (p > f0) {
            mHeightRow = 0;
            EnterFallToLedge();
            return;
        }

        f0 -= FX32_CONST(32);
        if (p > f0) {
            if (v > 0) {
                mHeightRow = 0;
                EnterLand();
                return;
            }
        } else if (v > 0) {
            int f1 = sTrmpRowHeights[1];

            if (p < f1 + FX32_CONST(48)) {
                if (p > f1) {
                    mHeightRow = 1;
                    EnterFallToLedge();
                    return;
                }

                f1 -= FX32_CONST(32);
                if (p > f1) {
                    mHeightRow = 1;
                    EnterLand();
                    return;
                }
            }
        }

        if (mVel.y > 0) {
            mAnim = TRMP2_ANIM_WALL_JUMP;
            mAnmModel.SetAnim(*sTrmpBounceAnimTable[mAnim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

            mAnmModel.currFrame = 0;
            Sound_PlayBank1Panned(0, mAnim, mPos.x);
        }

        PlayBank2AtScreenX(NCS_SE_MGS_MCLASH, mPos.x + FX32_CONST(128));
        mVel.x *= -1;
    } else if (mContact == TRMP2_CONTACT_WALL) {
        Clear();
        mVel.x *= -1;
    }

    {
        int r = mVel.x;
        if (r > DEG(90)) {
            ApproachLinear(mRotY, DEG(90), DEG(16.875));
        } else if (r < -DEG(90)) {
            ApproachLinear(mRotY, -DEG(90), DEG(16.875));
        } else {
            ApproachLinear(mRotY, (short)r, DEG(16.875));
        }
    }
}

void dMgTrmpln3DMario_c::BounceOffLineB() {
    Vector3 normal;
    Vector3 intoNormal;
    Vector3 bounce;
    int alongLine;
    int lineHalfLength;
    int dot;
    int scale;
    int fdivr;
    int vx;

    alongLine = mContactOffset;
    lineHalfLength = mContactHalfWidth;
    if (alongLine < 0)
        alongLine = -alongLine;

    {
        /* Kept (#821 r83): normal = mContactNormal and the three member copies
           move this body or a sibling BounceOffLine body. */
        Vector3 *src = &mContactNormal;
        normal.x = src->x;
        normal.y = src->y;
        normal.z = src->z;
    }

    dot = VEC_DotProduct(&mVel, &normal);
    scale = FX_MUL(dot, FX32_CONST(1.125));
    Vec3_MulScalar(&intoNormal, &normal, scale);
    VEC_Subtract(&mVel, &intoNormal, &mVel);

    fdivr = FX_Div(lineHalfLength, lineHalfLength + alongLine);
    mGravityStep = sTrmp3DGravityStep;

    scale = FX_MUL(sTrmp3DBounceScale, fdivr);
    Vec3_MulScalar(&bounce, &normal, scale);
    VEC_Add(&mVel, &bounce, &mVel);

    vx = mVel.x;
    if (vx < -FX32_CONST(1))
        vx = -FX32_CONST(1);
    else if (vx > FX32_CONST(1))
        vx = FX32_CONST(1);
    mVel.x = vx;

    {
        int half = sTrmp3DBounceScale >> 2;
        int cur = mVel.y;
        if (cur >= half)
            half = cur;
        mVel.y = half;
    }

    Clear();

    if (mAnim != 0) {
        mAnim = 0;
    } else {
        mAnim = 1;
    }

    mAnmModel.SetAnim(*sTrmpBounceAnimTable[mAnim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

    mAnmModel.currFrame = 0;
    Sound_PlayBank1Panned(0, mAnim, mPos.x);

    mState = &dMgTrmpln3DMario_c::StateBounce;

    StateBounce();
}

void dMgTrmpln3DMario_c::JumpOff() {
    int *p38;
    int b;

    mGravityStep = sTrmp3DGravityStep;
    mVel.x = sTrmp3DJumpOffSpeed + RAND_FX();

    b = mPos.x;
    if (b > 0)
        mVel.x = -mVel.x;

    p38 = &mVel.y;
    *p38 += (int)((((long long)sTrmp3DBounceScale << 11) + FX32_CONST(0.5)) >> 12);

    Clear();

    mAnim = 0;

    mAnmModel.SetAnim(*sTrmpBounceAnimTable[mAnim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

    mAnmModel.currFrame = 0;
    Sound_PlayBank1Panned(0, mAnim, mPos.x);

    mState = &dMgTrmpln3DMario_c::StateBounce;

    StateBounce();
}

void dMgTrmpln3DMario_c::StateMissed() {
    mTimer--;
    if (mTimer == 0) {
        Puff_Spawn(mScreenPos[0], TRMP_SCREEN_H);
        sTrmpMariosInPlay -= 1;
        ApproachLinear(sTrmp3DLives, 0, 1);
        Sound::PlayBank2_2D(NCS_SE_MGM_HERU_MARIO);
        EnterOffstage();
        return;
    }
    mVel.x = FX_MUL(mVel.x, FX32_CONST(0.75));
    {
        int v = mPos.x;
        if (v < -FX32_CONST(108)) {
            mPos.x = -FX32_CONST(108);
            return;
        }
        if (v > FX32_CONST(108))
            mPos.x = FX32_CONST(108);
    }
}

void dMgTrmpln3DMario_c::EnterMissed() {
    if (sTrmp3DLives > 1)
        D3D_PlaySeAtX(NCS_SE_MGS_MVFALL2, mPos.x);
    else
        Sound::PlayBank2_2D(NCS_SE_MGS_MVFALL1);
    mAnmModel.SetAnim(sTrmpAnimStruggle, ANIM_LOOP, FX32_CONST(0.5), 0);
    mTimer = TRMP2_STRUGGLE_FRAMES;
    mState = &dMgTrmpln3DMario_c::StateMissed;
}

void dMgTrmpln3DMario_c::StateFall() {
    int v;
    u16 state = mContact;

    if (state == 1) {
        BounceOffLineB();
        return;
    }
    if (state == TRMP2_CONTACT_LINE_A) {
        BounceOffLineA();
        return;
    }

    Camera_ProjectToScreen16(sMgMainCamera, &mPos, mScreenPos);

    v = mPos.x;

    if ((v < -FX32_CONST(92) && mVel.x < 0) || (v > FX32_CONST(92) && mVel.x > 0)) {
        int f0 = sTrmpRowHeights[0];
        int p = mPos.y;

        if (p > f0) {
            mHeightRow = 0;
            EnterFallToLedge();
            return;
        }

        f0 -= FX32_CONST(32);
        if (p > f0) {
            if (v > 0) {
                mHeightRow = 0;
                EnterLand();
                return;
            }
        } else if (v > 0) {
            int f1 = sTrmpRowHeights[1];

            if (p < f1 + FX32_CONST(48)) {
                if (p > f1) {
                    mHeightRow = 1;
                    EnterFallToLedge();
                    return;
                }

                f1 -= FX32_CONST(32);
                if (p > f1) {
                    mHeightRow = 1;
                    EnterLand();
                    return;
                }
            }
        }

        D3D_PlaySeAtX(NCS_SE_MGS_MCLASH, v);
        mVel.x *= -1;
    } else if (mContact == TRMP2_CONTACT_WALL) {
        Clear();
        mVel.x *= -1;
    }

    {
        int r = mVel.x;
        if (r > DEG(90)) {
            ApproachLinear(mRotY, DEG(90), DEG(16.875));
        } else if (r < -DEG(180)) {
            ApproachLinear(mRotY, -DEG(90), DEG(16.875));
        } else {
            ApproachLinear(mRotY, (short)r, DEG(16.875));
        }
    }

    if (mPos.y >= -FX32_CONST(200))
        return;

    EnterMissed();
}

void dMgTrmpln3DMario_c::EnterFall() {
    mState = &dMgTrmpln3DMario_c::StateFall;
    StateFall();
}

void dMgTrmpln3DMario_c::StateWalkBack() {
    short idx = mHeightRow;
    mPos.y = sTrmpRowHeights[idx];
    if (mPos.x >= FX32_CONST(91.998))
        return;
    sTrmpMariosOnLedges--;
    JumpOff();
}

void dMgTrmpln3DMario_c::EnterWalkBack() {
    mGravityStep = 0;
    mPos.y = sTrmpRowHeights[mHeightRow];
    mPos.z = 0;
    mVel.x = -FX32_CONST(1.5);
    mVel.y = 0;
    mVel.z = 0;
    mRotY = -DEG(90);
    mAnmModel.SetAnim(sTrmpAnimWalk, ANIM_LOOP, FX32_CONST(0.5), 0);
    mState = &dMgTrmpln3DMario_c::StateWalkBack;
}

void dMgTrmpln3DMario_c::StateOnLedge() {
    mPos.y = sTrmpRowHeights[mHeightRow];

    if (mAnmModel.file == sTrmpAnimJumpEnd) {
        if (mAnmModel.Finished() != 0) {
            mAnmModel.SetAnim(sTrmpAnimWalk, ANIM_LOOP, FX32_CONST(0.5), 0);
            return;
        }
    }

    if (mAnmModel.file == sTrmpAnimWalk) {
        if (mVel.x > 0) {
            if (mPos.x > FX32_CONST(112)) {
                mPos.x = FX32_CONST(112);
                mVel.x = 0;
                mAnmModel.SetAnim(sTrmpAnimTurn, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
            }
            return;
        }
        if (ApproachLinear(mRotY, DEG(90), DEG(11.25)) != 0)
            mVel.x = FX32_ONE;
        return;
    }

    if (mAnmModel.file == sTrmpAnimTurn) {
        if (mAnmModel.Finished() != 0) {
            mAnmModel.SetAnim(sTrmpAnimTurnEnd, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
            return;
        }
    }

    if (mAnmModel.file == sTrmpAnimTurnEnd) {
        if (mAnmModel.Finished() != 0)
            EnterWalkBack();
    }
}

void dMgTrmpln3DMario_c::EnterOnLedge() {
    int z = 0;
    mGravityStep = z;
    mPos.y = sTrmpRowHeights[mHeightRow];
    mPos.z = z;
    mVel.x = z;
    mVel.y = z;
    mVel.z = z;
    if (mState == &dMgTrmpln3DMario_c::StateFallToLedge) {
        mAnmModel.SetAnim(sTrmpAnimJumpEnd, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    } else {
        mAnmModel.SetAnim(sTrmpAnimWalk, ANIM_LOOP, FX32_CONST(0.5), 0);
    }
    {
        int *ctr = &sTrmpMariosOnLedges;
        int c = *ctr;
        *ctr = c + 1;
        mState = &dMgTrmpln3DMario_c::StateOnLedge;
    }
}

void dMgTrmpln3DMario_c::StateWalkIn() {
    mPos.y = sTrmpRowHeights[0];
    if (mPos.x <= -FX32_CONST(92.002))
        return;
    JumpOff();
}

void dMgTrmpln3DMario_c::Trmp3DMario_EnterWalkIn() {
    mGravityStep = 0;
    mPos.y = sTrmpRowHeights[0];
    mPos.z = 0;
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    mVel.x = FX32_CONST(1.5);
    mVel.y = 0;
    mVel.z = 0;
    mRotY = DEG(90);
    mAnmModel.SetAnim(sTrmpAnimWalk, ANIM_LOOP, FX32_CONST(0.5), 0);
    if (mState != &dMgTrmpln3DMario_c::StateOnGround) {
        sTrmpMariosInPlay += 1;
    }
    mState = &dMgTrmpln3DMario_c::StateWalkIn;
}

void dMgTrmpln3DMario_c::StateOnGround() {
    mPos.y = sTrmpRowHeights[0];

    if (mAnmModel.file == sTrmpAnimJumpEnd) {
        if (mAnmModel.Finished() != 0) {
            mAnmModel.SetAnim(sTrmpAnimWalk, ANIM_LOOP, FX32_CONST(0.5), 0);
            return;
        }
    }

    if (mAnmModel.file == sTrmpAnimWalk) {
        if (mVel.x < 0) {
            if (mPos.x < -FX32_CONST(112)) {
                mPos.x = -FX32_CONST(112);
                mVel.x = 0;
                mAnmModel.SetAnim(sTrmpAnimTurn, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
            }
            return;
        }
        if (ApproachLinear(mRotY, -DEG(90), DEG(11.25)) != 0)
            mVel.x = -FX32_ONE;
        return;
    }

    if (mAnmModel.file == sTrmpAnimTurn) {
        if (mAnmModel.Finished() != 0) {
            mAnmModel.SetAnim(sTrmpAnimTurnEnd, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
            return;
        }
    }

    if (mAnmModel.file == sTrmpAnimTurnEnd) {
        if (mAnmModel.Finished() != 0)
            this->Trmp3DMario_EnterWalkIn();
    }
}

void dMgTrmpln3DMario_c::EnterOnGround() {
    mGravityStep = 0;
    mPos.y = sTrmpRowHeights[0];
    mPos.z = 0;
    mVel.x = 0;
    mVel.y = 0;
    mVel.z = 0;
    mAnmModel.SetAnim(sTrmpAnimJumpEnd, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mState = &dMgTrmpln3DMario_c::StateOnGround;
}

int Trmp3DMario_IsOffstage(dMgTrmpln3DMario_c *mario) {
    return mario->mState == &dMgTrmpln3DMario_c::StateOffstage;
}

void dMgTrmpln3DMario_c::StateOffstage() {
    mPos.y = sTrmpRowHeights[0];
}

void dMgTrmpln3DMario_c::EnterOffstage() {
    mPos.y = sTrmpRowHeights[0];
    mPos.x = -FX32_CONST(144);
    mPos.z = 0;
    mVel.x = gZeroVector3.x;
    mVel.y = gZeroVector3.y;
    mVel.z = gZeroVector3.z;
    mGravityStep = 0;
    mAnmModel.SetAnim(sTrmpAnimWalk, ANIM_LOOP, FX32_CONST(0.5), 0);
    mState = &dMgTrmpln3DMario_c::StateOffstage;
}

int dMgTrmpln3DMario_c::Load() {
    BMD_File *f;
    int ret;

    f = dExtSimpleModel_c::LoadFile(sTrmpMarioModelFile);
    sTrmpAnimJump = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioJumpAnimFile);
    sTrmpAnimDoubleJump1 = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioDoubleJump1AnimFile);
    sTrmpAnimWallJump = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioWallJumpAnimFile);
    sTrmpAnimHangUp = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioHangUpAnimFile);
    sTrmpAnimRollJumpEnd = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioRollJumpEndAnimFile);
    sTrmpAnimWalk = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioWalkAnimFile);
    sTrmpAnimDoubleJump2 = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioDoubleJump2AnimFile);
    sTrmpAnimJumpEnd = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioJumpEndAnimFile);
    sTrmpAnimTurn = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioTurnAnimFile);
    sTrmpAnimTurnEnd = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioTurnEndAnimFile);
    sTrmpAnimBounce = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioRollJumpAnimFile);
    sTrmpAnimStruggle = (BCA_File *)dExtFrameCtrl_c::LoadFile(sTrmpMarioStruggleAnimFile);
    ret = mAnmModel.SetFile(f, 1, -1);
    mAnim = 0;
    if (sMgMainCamera != 0)
        Camera_ProjectToScreen16(sMgMainCamera, &mPos, mScreenPos);
    mGravityStep = 0;
    mAnmModel.SetDiffuseColor(GX_RGB(31, 31, 26));
    mAnmModel.SetAmbientColor(GX_RGB(29, 16, 0));
    EnterOffstage();
    return ret;
}

/* mAnmModel, then the base adapter (storing its vptr back), run after the
   body. */
dMgTrmpln3DMario_c::~dMgTrmpln3DMario_c() {
    sTrmpMarioModelFile.Release();
    sTrmpMarioJumpAnimFile.Release();
    sTrmpMarioDoubleJump1AnimFile.Release();
    sTrmpMarioWallJumpAnimFile.Release();
    sTrmpMarioHangUpAnimFile.Release();
    sTrmpMarioRollJumpEndAnimFile.Release();
    sTrmpMarioWalkAnimFile.Release();
    sTrmpMarioDoubleJump2AnimFile.Release();
    sTrmpMarioJumpEndAnimFile.Release();
    sTrmpMarioTurnAnimFile.Release();
    sTrmpMarioTurnEndAnimFile.Release();
    sTrmpMarioRollJumpAnimFile.Release();
    sTrmpMarioStruggleAnimFile.Release();
    sTrmpAnimJump = 0;
    sTrmpAnimDoubleJump1 = 0;
    sTrmpAnimWallJump = 0;
    sTrmpAnimHangUp = 0;
    sTrmpAnimRollJumpEnd = 0;
    sTrmpAnimWalk = 0;
    sTrmpAnimDoubleJump2 = 0;
    sTrmpAnimJumpEnd = 0;
    sTrmpAnimTurn = 0;
    sTrmpAnimTurnEnd = 0;
    sTrmpAnimBounce = 0;
    sTrmpAnimStruggle = 0;
}

/* The base adapter and mAnmModel are constructed before the (empty) body. */
dMgTrmpln3DMario_c::dMgTrmpln3DMario_c() {}

int Trmp3DMario_CountFinished(void) {
    int i;
    for (i = 0; i < sTrmp3DMarioCount; i++) {
        if (MARIO3D(sTrmp3DMarios)[i].mState != &dMgTrmpln3DMario_c::StateOffstage)
            return 0;
    }
    return 1;
}

void Trmp3DMario_StartAll(void) {
    int i;
    int off;
    i = 0;
    sTrmp3DGravityStep = FX32_CONST(0.0625);
    sTrmp3DFallSpeed = -FX32_CONST(4.5);
    if (sTrmp3DMarioCount <= 0)
        return;
    off = 0;
    do {
        ((dMgTrmpln3DMario_c *)(sTrmp3DMarios + off))->EnterByKind();
        ((dMgTrmpln3DMario_c *)(sTrmp3DMarios + off))->UpdateMatrix();
        i++;
        off += TRMP3D_MARIO_SIZE;
    } while (i < sTrmp3DMarioCount);
}

void Trmp3DMario_DrawAll(void) {
    Vector3 v;
    Vector3 w;

    v.x = 0;
    v.y = 0;
    v.z = -FX32_CONST(0.998);
    Vec3_RotateX(&v, DEG(45));
    Vec3_RotateY(&v, 0);
    G3_LightVector(GX_LIGHTID_0, v.x, v.y, v.z);

    w.x = 0;
    w.y = 0;
    w.z = -FX32_CONST(0.998);
    Vec3_RotateX(&w, -DEG(45));
    G3_LightVector(GX_LIGHTID_1, w.x, w.y, w.z);

    {
        int i;
        for (i = 0; i < sTrmp3DMarioCount; i++)
            ((dMgTrmpln3DMario_c *)(sTrmp3DMarios + i * TRMP3D_MARIO_SIZE))->Render();
    }

    Puff_DrawAll();
}

void Trmp3DMario_UpdateAll(void) {
    int i;
    for (i = 0; i < sTrmp3DMarioCount; i++)
        ((dMgTrmpln3DMario_c *)(sTrmp3DMarios + i * TRMP3D_MARIO_SIZE))->Update();
    if (sTrmpMariosOnLedges != 0)
        sTrmpAnyOnLedge[0] = 1;
    else
        sTrmpAnyOnLedge[0] = 0;
    Puff_UpdateAll();
}

void Trmp3DMario_ResetAll(unsigned int n, int spawnHeight) {
    int i;
    Trmp3DMario_SetTuning((n % 5 + n / 5) * FX32_CONST(0.08203125) + FX32_CONST(1.0)); /* n is the scene's mLevel: n % 5 + n / 5 steps of 0.082 above 1.0 (SetTuning caps it at 2.5) */
    Trmp3DMario_SetSpawnHeight(spawnHeight);
    sTrmp3DLives = TRMP_START_LIVES;
    sTrmpComboCount = 0;
    sTrmpMariosInPlay = 0;
    sTrmpMariosOnLedges = 0;
    for (i = 0; i < sTrmp3DMarioCount; i++) {
        ((dMgTrmpln3DMario_c *)(sTrmp3DMarios + i * TRMP3D_MARIO_SIZE))->EnterOffstage();
        ((dMgTrmpln3DMario_c *)(sTrmp3DMarios + i * TRMP3D_MARIO_SIZE))->UpdateMatrix();
    }
    Puff_ClearAll(0, 0);
}

void Trmp3DMario_SetTuning(int a) {
    int v;
    if (a > FX32_CONST(2.5))
        a = FX32_CONST(2.5);
    v = FX_Sqrt(a);
    sTrmp3DFallSpeed = FX_MUL(v, -FX32_CONST(2.25));
    sTrmp3DGravityStep = FX_MUL(a, FX32_CONST(0.0546875));
    sTrmp3DJumpOffSpeed = FX_MUL(v, FX32_CONST(0.75));
    sTrmp3DBounceScale = FX_MUL(v, FX32_CONST(4.5));
    sTrmp3DHardBounceScale = FX_MUL(v, FX32_CONST(5.25));
}

void Trmp3DMario_SetSpawnHeight(int n) {
    sTrmpRowHeights[0] = sTrmpRowBaseHeights[0] + (n << 12);
    sTrmpRowHeights[1] = sTrmpRowBaseHeights[1] + (n << 12);
}

int Trmp3DMario_InitPool(unsigned char *a0, int a1) {
    int i = 0;
    int off;
    char *x;
    sTrmp3DMarioCount = a1;
    sTrmp3DMarios = (char *)a0;
    if (a1 > 0) {
        off = 0;
        do {
            if (((dMgTrmpln3DMario_c *)(sTrmp3DMarios + off))->Load() == 0)
                return 0;
            x = sTrmp3DMarios + off;
            if (i < TRMP2_NUM_POINTERS)
                sTrmpJumpers[i] = x;
            i++;
            off += TRMP3D_MARIO_SIZE;
        } while (i < sTrmp3DMarioCount);
    }
    return 1;
}

/* The Clear slot each bounce runs also restarts the combo
   TrmpItem::UpdateWithJumper scores from. */
void dMgTrmpRingObjAdapter_c::Clear() {
    dMgTrmpObjAdapter_c::Clear();
    mItemHitCount = 0;
}

/* The base adapter is constructed before the body. */
dMgTrmpRingObjAdapter_c::dMgTrmpRingObjAdapter_c() {
    mItemHitCount = 0;
}

void dMgTrmpObjAdapter_c::Clear() {
    mContact = 0;
}

dMgTrmpObjAdapter_c::dMgTrmpObjAdapter_c() {
    mContact = 0;
}

/* Zero-filled .bss in the same span as the handles; none of it is dynamic.
 * The anim pointers are declared above. */
BCA_File *sTrmpAnimJump;
BCA_File *sTrmpAnimDoubleJump1;
BCA_File *sTrmpAnimWallJump;
BCA_File *sTrmpAnimHangUp;
BCA_File *sTrmpAnimRollJumpEnd;
BCA_File *sTrmpAnimWalk;
BCA_File *sTrmpAnimDoubleJump2;
BCA_File *sTrmpAnimJumpEnd;
BCA_File *sTrmpAnimTurn;
BCA_File *sTrmpAnimTurnEnd;
BCA_File *sTrmpAnimBounce;
BCA_File *sTrmpAnimStruggle;
BCA_File *sTrmpAnimSdown;
char *sTrmp3DMarios;
char *sTrmp2Marios;
int sTrmpMariosOnLedges;
int sTrmpGoalSlotCursor;
int sTrmpComboCount;
int sTrmpMariosInPlay;
int sTrmp3DMarioCount;
int sTrmp2MissTally;
int sTrmpItemHitsOff;
int sTrmp2MarioTarget;
int sTrmp2MarioCount;

/* Tuning words copied into the pools at startup. Address order is not
 * declaration order: mwcc sorts equal sizes with a heapsort. */
extern const volatile int sTrmp2RiseSpeedMaxDefault = 0x6000;
extern const volatile int sTrmp3DJumpOffSpeedDefault = 0xc00;
extern const volatile int sTrmp3DFallSpeedDefault = -0x2400;
extern const volatile int sTrmp3DHardBounceScaleDefault = 0x5400;
extern const volatile int sTrmp3DBounceScaleDefault = 0x4800;
extern const volatile int sTrmp2GravityStepDefault = 0xc0;
extern const volatile int sTrmp2FallSpeedDefault = -0x1c00;
extern const volatile int sTrmpSpeedScaleDefault = 0x5800;
extern const volatile int sTrmp2JumpOffSpeedDefault = 0xe00;
extern const volatile int sTrmp2DriftScaleDefault = 0x180;
extern const volatile int sTrmp3DGravityStepDefault = 0xe0;
extern const volatile int sTrmpRowBaseHeights[2] = {0x28000, -0x98000};

ModelFileA sTrmpMarioModelFile(ASSET_MARIO_MODEL_MG_BMD);
AnimFile sTrmpMarioJumpAnimFile(ASSET_JUMP_BCA);
AnimFile sTrmpMarioDoubleJump1AnimFile(ASSET_2JMP1_BCA);
AnimFile sTrmpMarioWallJumpAnimFile(ASSET_WJMP_BCA);
AnimFile sTrmpMarioHangUpAnimFile(ASSET_HANG_UP_BCA);
AnimFile sTrmpMarioRollJumpEndAnimFile(ASSET_ROLL_JUMP_END_BCA);
AnimFile sTrmpMarioWalkAnimFile(ASSET_WALK_BCA);
AnimFile sTrmpMarioDoubleJump2AnimFile(ASSET_2JMP2_BCA);
AnimFile sTrmpMarioJumpEndAnimFile(ASSET_JMPED_BCA);
AnimFile sTrmpMarioTurnAnimFile(ASSET_TURN_BCA);
AnimFile sTrmpMarioTurnEndAnimFile(ASSET_TRNED_BCA);
AnimFile sTrmpMarioRollJumpAnimFile(ASSET_ROLL_JUMP_BCA);
AnimFile sTrmpMarioStruggleAnimFile(ASSET_STRUGGLE_BCA);
AnimFile sTrmpMarioSdownAnimFile(ASSET_SDOWN_BCA);

int sTrmpRowHeights[2] = {sTrmpRowBaseHeights[0], sTrmpRowBaseHeights[1]};
int sTrmp3DFallSpeed = sTrmp3DFallSpeedDefault;
int sTrmp3DGravityStep = sTrmp3DGravityStepDefault;
int sTrmp3DJumpOffSpeed = sTrmp3DJumpOffSpeedDefault;
int sTrmp3DBounceScale = sTrmp3DBounceScaleDefault;
int sTrmp3DHardBounceScale = sTrmp3DHardBounceScaleDefault;

TrmpGoal sTrmpGoalSlots(-0x50000, 0x100000, 0, 0);
TrmpGoal sTrmpGoalSlot1(-0x30000, 0x100000, 0);
TrmpGoal sTrmpGoalSlot2(0x10000, 0x100000, 0);
TrmpGoal sTrmpGoalSlot3(0x10000, 0x100000, 0);
TrmpGoal sTrmpGoalSlot4(0x30000, 0x100000, 0);
TrmpGoal sTrmpGoalSlot5(0x50000, 0x100000, 0);

int sTrmp2FallSpeed = sTrmp2FallSpeedDefault;
int sTrmp2GravityStep = sTrmp2GravityStepDefault;
int sTrmp2JumpOffSpeed = sTrmp2JumpOffSpeedDefault;
int sTrmpSpeedScale = sTrmpSpeedScaleDefault;
int sTrmp2RiseSpeedMax = sTrmp2RiseSpeedMaxDefault;
int sTrmp2DriftScale = sTrmp2DriftScaleDefault;

TrmpGoal sTrmp2GoalSlots(-0x50000, 0x100000, 0, 0);
TrmpGoal sTrmp2GoalSlot1(-0x30000, 0x100000, 0);
TrmpGoal sTrmp2GoalSlot2(0x10000, 0x100000, 0);
TrmpGoal sTrmp2GoalSlot3(0x10000, 0x100000, 0);
TrmpGoal sTrmp2GoalSlot4(0x30000, 0x100000, 0);
TrmpGoal sTrmp2GoalSlot5(0x50000, 0x100000, 0);
