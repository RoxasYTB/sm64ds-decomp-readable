//cpp
/* *
 * daShark_c -- the lake shark (SHARK), ov090.
 *
 * Swims a closed path. Behavior advances mPathNodeIdx once the actor is
 * within 0x258000 of the current node, turns toward that node, and moves
 * forward at 0x14000. The hurt cylinder cycles three lateral offsets.
 *
 * The two state slots live in sSharkStates as one SharkStateTable:
 * enter is InitStateSwim and the per-frame body is StateSwim. Both are
 * static members taking the shark, so each .data descriptor is a
 * SharkFreeState function-pointer/PMF pair, and the table constructor
 * copies them into the BSS slots at startup. A PMF constant initializer
 * instead emits two extra @NNN objects and reorders .data.
 *
 * What stays:
 * - CheckPlayerHit: `if (hit->actorID != 0xbf)` is size 0x120 to 0x114.
 *   The int temporary stays.
 * - Behavior: clamping with `speed < mTerminalVelocity` and dropping the
 *   mSpeed.z copy is size 0x1c0 to 0x1b8 and shifts the calls. The
 *   compare-into-terminal and the copy stay.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daShark_c_AssetId { ASSET_HOJIRO_BMD = 0x0325, ASSET_HOJIRO_SWIM_BCA = 0x0326 };

#pragma defer_codegen off

#include "common.h"
#include "daShark_c.h"
#include "PathPtr.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "sound_data.h"

#define SHARK_HURT_DAMAGE 3  /* second argument of daPly_c::Hurt for this actor's attacks */

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define SHARK_PATH_ID_PARAM_MASK 0xff

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define SHARK_POS_SHIFT 3
#define SHARK_LAST_SWING_PHASE 2 /* mSwingPhase cycles 0, 1, 2: the hurt cylinder is centred, then offset +140 and -140 along Z */
#define SHARK_SWING_PHASE_MINUS_Z 2
#define SHARK_TURN_STEP_Y 0x180 /* per-frame step of the heading toward the next path node (about 3.4 degrees) */
#define SHARK_TURN_STEP_X 0x40 /* ...and of its pitch (about 0.35 degrees) */

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

/* local extern: no shared header declares these. */

void PlayBank3SoundAtPosition(unsigned int, const Vector3 *);

typedef daShark_c::StateFn SharkFn;

struct SharkState {
    SharkFn enter;
    SharkFn update;
};

/* Both state slots target static members, so each descriptor is a
 * function-pointer/PMF pair. The first word carries the code relocation;
 * the second is zero, like every other descriptor. */
union SharkFreeState {
    int (*fn)(daShark_c *);
    SharkFn pmf;
};

extern SharkFreeState sInitStateSwimPmf;
extern SharkFreeState sStateSwimPmf;

struct SharkStateTable {
    SharkFn slots[2];
    u8 tailFill[4];

    SharkStateTable() {
        slots[0] = sInitStateSwimPmf.pmf;
        slots[1] = sStateSwimPmf.pmf;
    }
};

extern ModelFile gHojiroModelFile;
extern AnimFile gHojiroSwimAnimationFile;
extern SharkStateTable sSharkStates;

daShark_c::~daShark_c() {}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

/* Step the hurt cylinder through its three offsets, then hurt the player
 * touching it unless the player is vanished. */
void daShark_c::CheckPlayerHit() {
    Vector3 offset;
    Vector3 pos;
    mSwingPhase += 1;
    if (mSwingPhase > SHARK_LAST_SWING_PHASE)
        mSwingPhase = 0;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    if (mSwingPhase == 1)
        offset.z = FX32_CONST(140);
    else if (mSwingPhase == SHARK_SWING_PHASE_MINUS_Z)
        offset.z = -FX32_CONST(140);
    Matrix4x3_FromRotationY(&gScratchMtx, 0);
    MTX_MultVec43(&offset, &gScratchMtx, &mClsnOffset);
    mdCcAcPos_c.SetPosRelativeToActor(mClsnOffset);
    if (mdCcAcPos_c.otherOwner == 0)
        return;
    dActor_c *hit = dActor_c::FindWithID(mdCcAcPos_c.otherOwner);
    {
        /* PLAYER */
        if (!IsPlayerActor(hit))
            return;
    }
    if (((daPly_c *)hit)->mIsVanish)
        return;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    ((daPly_c *)hit)->Hurt(pos, SHARK_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
}

/* Swim per-frame: the swim sound at the clip's first frame, the clip, then
 * the hit check. */
int daShark_c::StateSwim(daShark_c *self) {
    if ((u16)(self->mAnmModel.currFrame >> 12) == 0)
        PlayBank3SoundAtPosition(NCS_SE_SCT_FISH, &self->mCamSpacePos);
    self->mAnmModel.speed = FX32_ONE;
    self->mAnmModel.Advance();
    self->CheckPlayerHit();
    return 1;
}

/* Swim enter: start the swim clip. */
int daShark_c::InitStateSwim(daShark_c *self) {
    self->mAnmModel.SetAnim((BCA_File *)gHojiroSwimAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* Install a state record (enter PMF, then per-frame PMF) and run its enter
 * routine, if it has one. */
int daShark_c::SetState(StateFn *state) {
    StateFn *enter;

    mState = state;
    enter = mState;
    if (*enter == 0)
        return 1;
    return (this->*(*enter))();
}

/* Model matrix: position (>> 3, Vec3_Asr) and the X/Y/Z angles, built in
 * the scratch matrix and copied out. */
void daShark_c::UpdateModelMatrix() {
    Vector3 pos;

    Vec3_Asr(&pos, &mPos, SHARK_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, pos.x, pos.y, pos.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3 = gScratchMtx;
}

int daShark_c::CleanupResources() {
    gHojiroModelFile.Release();
    gHojiroSwimAnimationFile.Release();
    return 1;
}

void daShark_c::OnPendingDestroy() {}

int daShark_c::Render() {
    mAnmModel.Render((const Vector3 *)0);
    return 1;
}

int daShark_c::Behavior() {
    DecIfAbove0_Short(&mStateTimer);
    {
        SharkState *state = (SharkState *)mState;
        if (state->update != 0)
            (this->*(state->update))();
    }
    {
        PathPtr path;
        Vector3 node;
        Vector3 difference;
        Vector3 velocity;
        int distance;

        path.FromID(mPathID);
        path.GetNode(node, mPathNodeIdx);
        Vec3_Sub(&difference, &mPos, &node);
        distance = VEC_Mag(&difference);
        if (distance == 0 || distance <= FX32_CONST(600)) {
            mPathNodeIdx++;
            if (mPathNodeIdx >= mPathNodeCount)
                mPathNodeIdx = 0;
        }
        ApproachLinear(mPrevAngle.y, Vec3_HorzAngle(&mPos, &node), SHARK_TURN_STEP_Y);
        ApproachLinear(mPrevAngle.x, Vec3_VertAngle(&mPos, &node), SHARK_TURN_STEP_X);
        mAngle.x = mPrevAngle.x;
        mAngle.y = mPrevAngle.y;
        mAngle.z = mPrevAngle.z;
        velocity.y = velocity.x = velocity.z = 0;
        velocity.z = FX32_CONST(20);
        Matrix4x3_FromRotationY(&gScratchMtx, mPrevAngle.y);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mPrevAngle.x);
        MTX_MultVec43(&velocity, &gScratchMtx, &mSpeed);
    }
    {
        /* mSpeed.z is the z word of the vector just stored at mSpeed.x.
         * The copy is load-bearing. */
        int speed = mSpeed.y + mVertAccel;
        int terminalVelocity = mTerminalVelocity;
        int kept = mSpeed.z;
        if (speed >= terminalVelocity)
            terminalVelocity = speed;
        mSpeed.y = terminalVelocity;
        mSpeed.z = kept;
    }
    UpdatePosWithOnlySpeed(&mdCcAcPos_c);
    UpdateModelMatrix();
    mdCcAcPos_c.Clear();
    {
        daPly_c *player = ClosestPlayer();
        if (player != 0 && player->mIsVanish == 0)
            mdCcAcPos_c.Update();
    }
    return 1;
}

int daShark_c::InitResources() {
    /* Each PathPtr constructs at its declaration. The first call is
     * before the cylinder init and the second is after it. */
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gHojiroModelFile), 1, -1);
    dExtFrameCtrl_c::LoadFile(gHojiroSwimAnimationFile);
    mPathID = param1 & SHARK_PATH_ID_PARAM_MASK;
    if (mPathID < 0)
        mPathID = 0;
    {
        PathPtr path;
        path.FromID(mPathID);
        mPathNodeCount = path.NumNodes();
    }
    mTerminalVelocity = -FX32_CONST(60);
    mClsnOffset.x = 0;
    mClsnOffset.y = 0;
    mClsnOffset.z = 0;
    mdCcAcPos_c.Init(this, mClsnOffset, FX32_CONST(66), FX32_CONST(110), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    {
        PathPtr path;
        path.FromID(mPathID);
        mPathNodeIdx = 1;
        path.GetNode(mPos, mPathNodeIdx);
    }
    SetState(sSharkStates.slots);
    return 1;
}

daShark_c *daShark_c_classInit() {
    return new daShark_c();
}

/* Static-init globals (was the handwritten __sinit_ov090_02134020 shard).
 * Definition order is the retail initializer's construction order: the model
 * handle, then the animation handle, then the two state descriptors and
 * the state table they are copied into. */
ModelFile gHojiroModelFile(ASSET_HOJIRO_BMD);
AnimFile gHojiroSwimAnimationFile(ASSET_HOJIRO_SWIM_BCA);

SharkFreeState sInitStateSwimPmf = {&daShark_c::InitStateSwim};
SharkFreeState sStateSwimPmf = {&daShark_c::StateSwim};

SharkStateTable sSharkStates;
