//cpp
/*
 * daUdlift_c: the up/down lift of ov095, one class behind three profiles --
 * UDLIFT_TERESA (0x20), UDLIFT (0x21) and RC_RIFT02 (0x83). The tree's
 * earlier factory names put them in Big Boo's Haunt, Hazy Maze Cave and
 * Rainbow Ride; that placement comes from those names, not from anything read
 * out of the ROM here.
 *
 * It waits at one end of a vertical shaft, travels when a rider boards or the
 * player crosses the middle, and stops at the other end. Behavior dispatches
 * mState through sUdliftStates, the pointer-to-member table the overlay
 * static initializer fills:
 *
 *   0 StateWait          wait at the current end
 *   1 StateMoveUp        climb to mTopY
 *   2 StateMoveDown      descend to mBottomY
 *   3 StateStop          stopped; wait again once re-armed
 *   4 StateStopAtBottom  stopped at the bottom; climb once re-armed
 *
 * mMode is 0 for UDLIFT_TERESA and UDLIFT (follow the player) and 1 for
 * RC_RIFT02 (park in StateStopAtBottom). InitResources never stores 2; the
 * mMode == 2 arm is still in the cartridge.
 *
 * The destructor is inline and empty in include/daUdlift_c.h, so
 * InitResources is the key function and the header emits D1 then D0 with no
 * D2. mwccarm emits .text in reverse source order, so the functions below are
 * written from the highest address down. Do not reorder them, and do not
 * write the destructor out of line.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daUdlift_c_AssetId {
    ASSET_CV_UD_LIFT_BMD = 0x05db,
    ASSET_CV_UD_LIFT_KCL = 0x05dc,
    ASSET_RC_RIFT02_BMD = 0x06ab,
    ASSET_RC_RIFT02_KCL = 0x06ac,
    ASSET_TH_LIFT_BMD = 0x06bf,
    ASSET_TH_LIFT_KCL = 0x06c0
};

#include "daUdlift_c.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "Sound.h"
#include "math/Approach.h"
#include "sound_data.h"

/* daUdlift_c::mState, the index into sUdliftStates. */
#define STATE_WAIT 0
#define STATE_MOVE_UP 1
#define STATE_MOVE_DOWN 2
#define STATE_STOP 3
#define STATE_STOP_AT_BOTTOM 4

/* daUdlift_c::mMode. */
#define UDLIFT_MODE_FOLLOW 0       /* UDLIFT_TERESA, UDLIFT */
#define UDLIFT_MODE_PARK_BOTTOM 1  /* RC_RIFT02 */
#define UDLIFT_MODE_UNUSED 2       /* never stored */

/* daUdlift_c::mVariant, the model/collision/CLPS table index. */
#define UDLIFT_VARIANT_TERESA 0
#define UDLIFT_CLSN_SCALE 0x199
#define UDLIFT_TOP_SPEED FX32_CONST(10) /* the lift accelerates up to this speed in either direction... */
#define UDLIFT_ACCEL FX32_CONST(2) /* ...by this much per frame */
#define UDLIFT_QUAKE_STRENGTH FX32_CONST(800) /* Earthquake's second argument when the lift lands at either end */
#define UDLIFT_VARIANT_UDLIFT 1
#define UDLIFT_VARIANT_RC_RIFT02 2

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

typedef void (daUdlift_c::*State)();

/* Profile ids from the ROM debug-name table. */
enum {
    UDLIFT_TERESA = 0x20, /* Big Boo's Haunt */
    UDLIFT = 0x21,        /* Hazy Maze Cave */
    RC_RIFT02 = 0x83      /* Rainbow Ride */
};

/* This int-returning predicate is what makes the ROM materialize 0/1
   before testing it. */
static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

extern ModelFile gThLiftModelFile;
extern ModelFile gCvUdLiftModelFile;
extern ModelFile gRcRift02ModelFile;
extern ClsnFile gThLiftCollisionFile;
extern ClsnFile gCvUdLiftCollisionFile;
extern ClsnFile gRcRift02CollisionFile;

/* Per-variant model and collision files, and the CLPS block handed to
 * dBgW_KcMbg::SetFile, all indexed by mVariant. */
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
/* The state table, indexed by mState. */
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

/* The mesh collider's touch callback is (collider, owner, other); the lift
 * only needs the back two, so this veneer drops the first argument. Its
 * address is stored at dBgW+0x1c, so it is a static member. */
void daUdlift_c::OnMeshClsnTouch(void *collider, daUdlift_c *self, daPly_c *player) {
    self->LatchRider(player);
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

/* If the touching actor is the player (0xbf), hold it as mRider and mark
 * the lift ridden this frame. */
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

    /* The top of the shaft is where the lift was placed and the spawn word
       says how far down it travels. The mMode == 2 arm is unreachable here:
       only 0 and 1 are ever stored. */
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

    /* Waiting or stopped: once the rider is on the ground and mIsRidden is
       clear, forget them and arm the trigger again. */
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

/* State 0, waiting. A newly boarded rider sends the lift to the other end.
 * Otherwise, when the closest player crosses mMiddleY away from the lift, the
 * lift follows: it jumps straight there if the player was already past the
 * middle last frame, and travels there if not. */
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
        /* RC_RIFT02 does not follow the player across the middle. */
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

/* State 1, climbing: speed up toward 10 units a frame and stop at mTopY. */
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

/* State 2, descending: speed up toward 10 units a frame and stop at
 * mBottomY. */
void daUdlift_c::StateMoveDown()
{
    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_MOVE, mCamSpacePos, 0);
    /* UDLIFT plays a one-shot (bank 3, id 0x40) on the first frame. One
       Vector3& shared with PlayLong grows this function, so this call names
       mCamSpacePos again. */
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

/* State 4, stopped at the bottom: on the first frame play bank-3 sound 0x6b
 * and call Earthquake at the lift, then climb again once re-armed. */
void daUdlift_c::StateStopAtBottom()
{
    mSpeed.y = 0;
    if (mStateTimer == 0) {
        Vector3 &camPos = mCamSpacePos;
        Sound::PlayBank3(NCS_SE_SCT_LIFT_STOP, camPos);
        /* memberwise stores: the (x,y,z) ctor form batches the loads */
        Vector3 pos;
        pos.x = mPos.x;
        pos.y = mPos.y;
        pos.z = mPos.z;
        Earthquake(pos, UDLIFT_QUAKE_STRENGTH);
    }
    if (mIsArmed == 1)
        mState = STATE_MOVE_UP;
}

/* State 3, stopped: the same first-frame sound and Earthquake, then wait
 * again once re-armed. */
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

/* Static-init globals (was the handwritten __sinit_ov095_0213722c shard).
 * Definition order is the retail initializer's construction order: the
 * three model handles (files 0x6bf/0x5db/0x6ab), the three collision
 * handles (files 0x6c0/0x5dc/0x6ac), then the five state records copied
 * from the ROM PMF constants. */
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
