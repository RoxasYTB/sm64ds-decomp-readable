enum daShark_c_AssetId { ASSET_HOJIRO_BMD = 0x0325, ASSET_HOJIRO_SWIM_BCA = 0x0326 };

#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/enemy/shark.h"
#include "engine/path/path_cursor.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define SHARK_HURT_DAMAGE 3

#define SHARK_PATH_ID_PARAM_MASK 0xff

#define SHARK_POS_SHIFT 3
#define SHARK_LAST_SWING_PHASE 2
#define SHARK_SWING_PHASE_MINUS_Z 2
#define SHARK_TURN_STEP_Y 0x180
#define SHARK_TURN_STEP_X 0x40

#define ACTOR_PLAYER 191

void PlayBank3SoundAtPosition(unsigned int, const Vector3 *);

typedef daShark_c::StateFn SharkFn;

struct SharkState {
    SharkFn enter;
    SharkFn update;
};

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

int daShark_c::StateSwim(daShark_c *self) {
    if ((u16)(self->mAnmModel.currFrame >> 12) == 0)
        PlayBank3SoundAtPosition(NCS_SE_SCT_FISH, &self->mCamSpacePos);
    self->mAnmModel.speed = FX32_ONE;
    self->mAnmModel.Advance();
    self->CheckPlayerHit();
    return 1;
}

int daShark_c::InitStateSwim(daShark_c *self) {
    self->mAnmModel.SetAnim((BCA_File *)gHojiroSwimAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daShark_c::SetState(StateFn *state) {
    StateFn *enter;

    mState = state;
    enter = mState;
    if (*enter == 0)
        return 1;
    return (this->*(*enter))();
}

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

ModelFile gHojiroModelFile(ASSET_HOJIRO_BMD);
AnimFile gHojiroSwimAnimationFile(ASSET_HOJIRO_SWIM_BCA);

SharkFreeState sInitStateSwimPmf = {&daShark_c::InitStateSwim};
SharkFreeState sStateSwimPmf = {&daShark_c::StateSwim};

SharkStateTable sSharkStates;
