//cpp
/* daPukupuku_c -- Cheep Cheep (PUKUPUKU).
 *
 * Swims out from its spawn point, pauses, then swims again. InitResources
 * records the home position and installs the swim state. Behavior handles
 * Yoshi, steps the state timer, runs the current state, and hurts Mario on
 * contact. The swim state picks a random heading and speed; if it gets too
 * far from home it turns back. When the timer expires it pauses (speed 0),
 * then starts swimming again.
 *
 * Source order is the reverse of the ROM. mwccarm emits one .text section per
 * function in reverse source order. Do not reorder. The inline destructor in
 * daPukupuku_c.h emits D1 then D0 from `return new`; g_profile_PUKUPUKU stays
 * outside this TU.
 *
 * What stays:
 * - Render: `if ((mFlags & 0x40000) != 0) return 1` shrinks the function
 *   0x50 -> 0x44. The compare has to land in an int (`int b = ((mFlags &
 *   0x40000) != 0); if (b)`). mAnmModel.Render(0) itself matches.
 * - StatePause and StateSwim: `mStateTimer == 0` is ldrsh. The ROM is ldrh,
 *   so the test is `(unsigned short)mStateTimer == 0`. One word in
 *   StatePause.
 * - SetState calls through PukuStateC, the incomplete class the state PMF
 *   type is declared against.
 */

#include "common.h"
#include "daPukupuku_c.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "dExtFrameCtrl_c.h"
#include "decl_common.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "LevelRng.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define PUKUPUKU_DIRECTION_MASK 0xf /* swim heading: one of 16 directions, DEG(22.5) apart */
#define PUKUPUKU_PHASE_TIMER_RANDOM_MASK 0x3f /* random part of a swim or pause timer: 0..63 frames... */
#define PUKUPUKU_PHASE_TIMER_MIN 50 /* ...on top of this many */
#define PUKUPUKU_STATE_SWIM_STATE_TIMER_FRAMES 50

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define PUKUPUKU_POS_SHIFT 3

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_YOSHI_MOUTH_B 0x40000

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

/* Behavior calls the main PMF, which sits 8 bytes into the state record. */
typedef void (dEnemyBase_c::*PukuMainPMF)();
struct PukuMainView {
    char enter[8];
    PukuMainPMF main;
};

/* One 8-byte state word (a pointer-to-member: function address, this-delta).
 * The four words live in .data; each state row copies two of them. */
typedef int (daPukupuku_c::*PukuStateEntry)();
struct PukuStateRow {
    PukuStateEntry enter, update;
};

/* Collision-cylinder offset (0, -0x1e000, 0). A POD twin, not Vector3: a
 * Vector3 global with its constructor would move to .bss and need a static
 * initializer the ROM does not have. */
struct PukuBodyOffset {
    fx32 x, y, z;
};

extern ModelFile gPukupukuModelFile;
extern AnimFile gPukupukuSwimAnimationFile;
extern PukuStateRow sPukupukuSwimState;
extern PukuStateRow sPukupukuPauseState;

extern PukuBodyOffset sPukupukuColliderOffset;

int *daPukupuku_c_classInit(void) {
    return (int *)new daPukupuku_c;
}

int daPukupuku_c::InitResources() {
    struct BMD_File *bmd;
    struct Vector3 v;

    bmd = (struct BMD_File *)dExtSimpleModel_c::LoadFile(gPukupukuModelFile);
    mAnmModel.SetFile(bmd, 1, -1);

    dExtFrameCtrl_c::LoadFile(gPukupukuSwimAnimationFile);

    v.x = sPukupukuColliderOffset.x;
    v.y = sPukupukuColliderOffset.y;
    v.z = sPukupukuColliderOffset.z;
    mdCcAcPos_c.Init(this, v, FX32_CONST(50), FX32_CONST(60), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_YOSHI_TONGUE);

    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mAngle.y = mPrevAngle.y;
    mWithMeshClsn.Init(this, FX32_CONST(30), FX32_CONST(30), 0, 0);

    mAnmModel.SetAnim((BCA_File *)gPukupukuSwimAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);

    SetState((PukuStatePMF *)&sPukupukuSwimState);
    return 1;
}

int daPukupuku_c::Behavior() {
    if (UpdateYoshiEat(mWithMeshClsn) != 0) {
        mdCcAcPos_c.Clear();
        if (mEatenByYoshi != 0) {
            if (mSpitOutTimer == 0) {
                mdCcAcPos_c.Update();
            }
        }
        UpdateModelMatrix();
        return 1;
    }

    DecIfAbove0_Short(&mStateTimer);
    UpdatePos(&mdCcAcPos_c);
    {
        PukuMainView *q = (PukuMainView *)mState;
        if (q->main != 0)
            (this->*(q->main))();
    }
    mAngle.y = mPrevAngle.y;
    mAnmModel.speed = FX32_ONE;
    static_cast<dExtFrameCtrl_c &>(mAnmModel).Advance();
    UpdateModelMatrix();
    CheckPlayerHit();
    mdCcAcPos_c.Clear();
    {
        daPly_c *p = ClosestPlayer();
        if (p != 0 && p->mIsVanish == 0) {
            mdCcAcPos_c.Update();
        }
    }
    return 1;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daPukupuku_c::Render() {
    if (IsInYoshiMouth(this))
        return 1;
    mAnmModel.Render(0);
    return 1;
}

void daPukupuku_c::OnPendingDestroy() {}

int daPukupuku_c::CleanupResources() {
    gPukupukuModelFile.Release();
    gPukupukuSwimAnimationFile.Release();
    return 1;
}

/* Model matrix: position (>> 3, Vec3_Asr) and the X/Y/Z angles, built in the
 * scratch matrix and copied out. */
void daPukupuku_c::UpdateModelMatrix() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, PUKUPUKU_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3 = gScratchMtx;
}

/* Install a state record and run its enter routine, if it has one. */
struct PukuStateC {};
int daPukupuku_c::SetState(PukuStatePMF *p) {
    mState = p;
    PukuStatePMF *q = mState;
    if (*q == 0)
        return 1;
    return (((PukuStateC *)this)->**q)();
}

/* Swim enter: a random heading (one of sixteen), 50..113 frames, speed 5.0. */
int daPukupuku_c::InitStateSwim() {
    unsigned int r = RandomIntInternal(&gActorRng.value);
    mTargetAngleY = ((r >> 8) & PUKUPUKU_DIRECTION_MASK) << 0xc;
    r = RandomIntInternal(&gActorRng.value);
    mStateTimer = (s16)(((r >> 8) & PUKUPUKU_PHASE_TIMER_RANDOM_MASK) + PUKUPUKU_PHASE_TIMER_MIN);
    mHorzSpeed = FX32_CONST(5);
    return 1;
}

/* Swim main: past 1000.0 from home, head back home for 50 frames; turn toward
 * mTargetAngleY; pause when the timer runs out. */
int daPukupuku_c::StateSwim() {
    if (Vec3_Dist(&mPos, &mHomePos) > FX32_CONST(1000)) {
        mStateTimer = PUKUPUKU_STATE_SWIM_STATE_TIMER_FRAMES;
        mTargetAngleY = Vec3_HorzAngle(&mPos, &mHomePos);
    }
    ApproachAngle(&mPrevAngle.y, mTargetAngleY, 1, DEG(1.40625), DEG(2.8125));
    if (mStateTimer == 0)
        SetState((PukuStatePMF *)&sPukupukuPauseState);
    return 1;
}

/* Pause enter: stop for 50..113 frames. */
int daPukupuku_c::InitStatePause() {
    unsigned int r = RandomIntInternal(&gActorRng.value);
    mStateTimer = (s16)(((r >> 8) & PUKUPUKU_PHASE_TIMER_RANDOM_MASK) + PUKUPUKU_PHASE_TIMER_MIN);
    mHorzSpeed = 0;
    return 1;
}

/* Pause main: swim again when the timer runs out. */
int daPukupuku_c::StatePause() {
    if (mStateTimer == 0) {
        SetState((PukuStatePMF *)&sPukupukuSwimState);
    }
    return 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

/* Move the hit cylinder to its body offset, then hurt the player touching
 * it unless the player is vanished. */
void daPukupuku_c::CheckPlayerHit() {
    Vector3 v;
    v.x = sPukupukuColliderOffset.x;
    v.y = sPukupukuColliderOffset.y;
    v.z = sPukupukuColliderOffset.z;
    mdCcAcPos_c.SetPosRelativeToActor(v);
    {
        unsigned int id = mdCcAcPos_c.otherOwner;
        if (id == 0)
            return;
        {
            daPly_c *a = (daPly_c *)dActor_c::FindWithID(id);
            if (!IsPlayerActor(a))
                return;
            if (a->mIsVanish != 0)
                return;
            {
                Vector3 hv;
                hv.x = mPos.x;
                hv.y = mPos.y;
                hv.z = mPos.z;
                a->Hurt(hv, 1, FX32_CONST(12), 1, 0, 1);
            }
        }
    }
}

/* D0 is emitted from ~daPukupuku_c() in the header. */

/* D1 is emitted from the same inline destructor. */

/* Static-init globals (was the handwritten __sinit_ov090_02133f4c shard).
 * Definition order is the retail initializer's construction order: the model
 * handle (file 0x418), then the animation handle (file 0x419), then the swim
 * row (InitStateSwim, StateSwim) and the pause row (InitStatePause,
 * StatePause). */
/* Runtime asset handles resolved through the overlay 0 file table. */
enum daPukupuku_c_AssetId {
    ASSET_PUKUPUKU_BMD = 0x0418,
    ASSET_PUKUPUKU_SWIM_BCA = 0x0419
};

ModelFile gPukupukuModelFile(ASSET_PUKUPUKU_BMD);
AnimFile gPukupukuSwimAnimationFile(ASSET_PUKUPUKU_SWIM_BCA);
PukuStateRow sPukupukuSwimState = {&daPukupuku_c::InitStateSwim, &daPukupuku_c::StateSwim};
PukuStateRow sPukupukuPauseState = {&daPukupuku_c::InitStatePause, &daPukupuku_c::StatePause};

PukuBodyOffset sPukupukuColliderOffset = {0, -0x1e000, 0};
