enum daUdlift_c_AssetId {
    ASSET_CV_UD_LIFT_BMD = 0x05db,
    ASSET_CV_UD_LIFT_KCL = 0x05dc,
    ASSET_RC_RIFT02_BMD = 0x06ab,
    ASSET_RC_RIFT02_KCL = 0x06ac,
    ASSET_TH_LIFT_BMD = 0x06bf,
    ASSET_TH_LIFT_KCL = 0x06c0
};

#include "game/actors/platform/up_down_lift.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "audio/sound_ids.h"

#define STATE_WAIT 0
#define STATE_MOVE_UP 1
#define STATE_MOVE_DOWN 2
#define STATE_STOP 3
#define STATE_STOP_AT_BOTTOM 4

#define UDLIFT_MODE_FOLLOW 0
#define UDLIFT_MODE_PARK_BOTTOM 1
#define UDLIFT_MODE_UNUSED 2

#define UDLIFT_VARIANT_TERESA 0
#define UDLIFT_CLSN_SCALE 0x199
#define UDLIFT_TOP_SPEED FX32_CONST(10)
#define UDLIFT_ACCEL FX32_CONST(2)
#define UDLIFT_QUAKE_STRENGTH FX32_CONST(800)
#define UDLIFT_VARIANT_UDLIFT 1
#define UDLIFT_VARIANT_RC_RIFT02 2

#define ACTOR_PLAYER 191

typedef void (daUdlift_c::*State)();

enum {
    UDLIFT_TERESA = 0x20,
    UDLIFT = 0x21,
    RC_RIFT02 = 0x83
};

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

extern ModelFile gThLiftModelFile;
extern ModelFile gCvUdLiftModelFile;
extern ModelFile gRcRift02ModelFile;
extern ClsnFile gThLiftCollisionFile;
extern ClsnFile gCvUdLiftCollisionFile;
extern ClsnFile gRcRift02CollisionFile;

extern SharedFilePtr *const sUdliftModelFiles[3] = {
    &gThLiftModelFile,
    &gCvUdLiftModelFile,
    &gRcRift02ModelFile,
};
extern SharedFilePtr *const sUdliftCollisionFiles[3] = {
    &gThLiftCollisionFile,
    &gCvUdLiftCollisionFile,
    &gRcRift02CollisionFile,
};
extern CLPS_Block *sUdliftClpsBlocks[];
extern State sUdliftStates[];

daUdlift_c *daUdlift_c_classInit_UDLIFT_TERESA() {
    return new daUdlift_c();
}

daUdlift_c *daUdlift_c_classInit_UDLIFT() {
    return new daUdlift_c();
}

daUdlift_c *daUdlift_c_classInit_RC_RIFT02() {
    return new daUdlift_c();
}

void daUdlift_c::OnMeshClsnTouch(void *collider, daUdlift_c *self, daPly_c *player) {
    self->LatchRider(player);
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

void daUdlift_c::LatchRider(daPly_c *player) {
    if (IsPlayerActor(player)) {
        mRider = player;
        mIsRidden = 1;
    }
}

int daUdlift_c::InitResources()
{
    mMode = UDLIFT_MODE_FOLLOW;
    if (IsActorID(this, UDLIFT_TERESA)) {
        mVariant = UDLIFT_VARIANT_TERESA;
    } else if (IsActorID(this, UDLIFT)) {
        mVariant = UDLIFT_VARIANT_UDLIFT;
    } else if (IsActorID(this, RC_RIFT02)) {
        mVariant = UDLIFT_VARIANT_RC_RIFT02;
        mMode = UDLIFT_MODE_PARK_BOTTOM;
    } else {
        return 0;
    }

    mModel.SetFile(dExtSimpleModel_c::LoadFile(*sUdliftModelFiles[mVariant]), 1, -1);
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*sUdliftCollisionFiles[mVariant]), mClsnMat, UDLIFT_CLSN_SCALE,
                          mAngle.y, *sUdliftClpsBlocks[mVariant]);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.SetStoodOnCallback((::StoodOnCallback)&daUdlift_c::OnMeshClsnTouch);
    mRider = 0;
    mState = STATE_WAIT;

    if (mMode == UDLIFT_MODE_UNUSED)
        mTopY = mPos.y + ((u16)mPrevAngle.z << 12);
    else
        mTopY = mPos.y;
    mBottomY = mTopY - ((u16)mPrevAngle.x << 12);
    mMiddleY = (mTopY + mBottomY) / 2;
    mIsAtBottom = 0;
    mIsArmed = 1;
    mIsRidden = 0;
    mSoundHandle = 0;
    return 1;
}

int daUdlift_c::Behavior()
{
    int oldState;

    mClosestPlayer = ClosestPlayer();
    oldState = mState;
    (this->*sUdliftStates[oldState])();
    mStateTimer += 1;
    if (oldState != mState)
        mStateTimer = 0;

    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0) != 0)
        UpdateClsnPosAndRot();

    if (mState == STATE_WAIT || mState == STATE_STOP || mState == STATE_STOP_AT_BOTTOM) {
        if (mRider != 0 && mRider->IsInAir() == 0 && mIsRidden == 0) {
            mRider = 0;
            mIsArmed = 1;
        }
    }
    mIsRidden = 0;
    if (mClosestPlayer != 0)
        mPlayerPosY = mClosestPlayer->mPos.y;
    return 1;
}

int daUdlift_c::Render()
{
    mModel.Render(0);
    return 1;
}

int daUdlift_c::CleanupResources()
{
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    sUdliftModelFiles[mVariant]->Release();
    sUdliftCollisionFiles[mVariant]->Release();
    return 1;
}

void daUdlift_c::StateWait()
{
    daPly_c *player;
    int middleY;

    if (mIsAtBottom == 0) {
        if (mRider != 0 && mIsArmed == 1) {
            mState = STATE_MOVE_DOWN;
            mIsArmed = 0;
            return;
        }
        player = mClosestPlayer;
        if (player == 0)
            return;
        middleY = mMiddleY;
        if (player->mPos.y > middleY)
            return;
        if (IsActorID(this, RC_RIFT02))
            return;
        if (mPlayerPosY > middleY) {
            mPos.y = mBottomY;
            mIsAtBottom = 1;
        } else {
            mState = STATE_MOVE_DOWN;
        }
        return;
    }

    if (mRider != 0 && mIsArmed == 1) {
        mState = STATE_MOVE_UP;
        mIsArmed = 0;
        return;
    }
    player = mClosestPlayer;
    if (player == 0)
        return;
    middleY = mMiddleY;
    if (player->mPos.y < middleY)
        return;
    if (mPlayerPosY < middleY) {
        mPos.y = mTopY;
        mIsAtBottom = 0;
    } else {
        mState = STATE_MOVE_UP;
    }
}

void daUdlift_c::StateMoveUp()
{
    Vector3 &camPos = mCamSpacePos;
    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_MOVE, camPos, 0);
    ApproachLinear(mSpeed.y, UDLIFT_TOP_SPEED, UDLIFT_ACCEL);
    mPos.y += mSpeed.y;
    if (mPos.y < mTopY)
        return;
    mPos.y = mTopY;
    mIsAtBottom = 0;

    if (mMode != UDLIFT_MODE_FOLLOW) {
        mState = STATE_STOP;
        return;
    }
    if (mClosestPlayer != 0 && mClosestPlayer->mPos.y <= mMiddleY) {
        mState = STATE_MOVE_DOWN;
        return;
    }
    mState = STATE_STOP;
}

void daUdlift_c::StateMoveDown()
{
    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_MOVE, mCamSpacePos, 0);

    if (mStateTimer == 0 && IsActorID(this, UDLIFT))
        Sound::PlayBank3(NCS_SE_SCT_METALBALL_BOUND, mCamSpacePos);

    ApproachLinear(mSpeed.y, -UDLIFT_TOP_SPEED, -UDLIFT_ACCEL);
    mPos.y += mSpeed.y;
    if (mPos.y > mBottomY)
        return;
    mPos.y = mBottomY;
    mIsAtBottom = 1;

    if (mMode == UDLIFT_MODE_PARK_BOTTOM) {
        mState = STATE_STOP_AT_BOTTOM;
        return;
    }
    if (mMode == UDLIFT_MODE_UNUSED) {
        mState = STATE_STOP;
        return;
    }
    if (mClosestPlayer != 0 && mClosestPlayer->mPos.y >= mMiddleY) {
        mState = STATE_MOVE_UP;
        return;
    }
    mState = STATE_STOP;
}

void daUdlift_c::StateStopAtBottom()
{
    mSpeed.y = 0;
    if (mStateTimer == 0) {
        Vector3 &camPos = mCamSpacePos;
        Sound::PlayBank3(NCS_SE_SCT_LIFT_STOP, camPos);
        Vector3 pos;
        pos.x = mPos.x;
        pos.y = mPos.y;
        pos.z = mPos.z;
        Earthquake(pos, UDLIFT_QUAKE_STRENGTH);
    }
    if (mIsArmed == 1)
        mState = STATE_MOVE_UP;
}

void daUdlift_c::StateStop()
{
    mSpeed.y = 0;
    if (mStateTimer == 0) {
        Vector3 &camPos = mCamSpacePos;
        Sound::PlayBank3(NCS_SE_SCT_LIFT_STOP, camPos);
        Vector3 pos;
        pos.x = mPos.x;
        pos.y = mPos.y;
        pos.z = mPos.z;
        Earthquake(pos, UDLIFT_QUAKE_STRENGTH);
    }
    if (mIsArmed == 1)
        mState = STATE_WAIT;
}

ModelFile gThLiftModelFile(ASSET_TH_LIFT_BMD);
ModelFile gCvUdLiftModelFile(ASSET_CV_UD_LIFT_BMD);
ModelFile gRcRift02ModelFile(ASSET_RC_RIFT02_BMD);
ClsnFile gThLiftCollisionFile(ASSET_TH_LIFT_KCL);
ClsnFile gCvUdLiftCollisionFile(ASSET_CV_UD_LIFT_KCL);
ClsnFile gRcRift02CollisionFile(ASSET_RC_RIFT02_KCL);
State sUdliftStates[6] = {
    &daUdlift_c::StateWait, &daUdlift_c::StateMoveUp,       &daUdlift_c::StateMoveDown,
    &daUdlift_c::StateStop, &daUdlift_c::StateStopAtBottom,
};
