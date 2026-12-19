#include "game/actors/enemy/lava_bubble.h"
#include "game/player/player_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191
#define ACTOR_BUBBLE 214

#define BBL_FOUNTAIN_WAIT 180
#define BBL_JUMP_TIME 135

extern daBbl_c::State sFountainState;
extern daBbl_c::State sJumpState;

daBbl_c *daBbl_c_classInit() {
    return new daBbl_c();
}

s32 daBbl_c::OnYoshiTryEat() {
    return YOSHI_EAT_FIRE;
}

int daBbl_c::InitResources() {
    mJumps = (param1 & 1) ^ 1;
    if (mJumps == 0) {
        mdCcAc_c.Init(this, 0, 0, DCC_DISABLED, 0);
    } else {
        mdCcAc_c.Init(this, FX32_CONST(50), FX32_CONST(80), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_YOSHI_TONGUE);
    }
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    if (mJumps == 0) {
        mFlags |= MFLAG_CLIP_BEHAVIOR;
    } else {
        mVertAccel = -FX32_CONST(4);
        mTerminalVelocity = -FX32_CONST(60);
    }
    mStateTimer = 0;
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    mWithMeshClsn.SetLimMovFlag();
    if (mJumps != 0) {
        SetState(&sJumpState);
    } else {
        SetState(&sFountainState);
    }
    return 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

int daBbl_c::Behavior() {
    int flags = mFlags;
    int held = (flags & MFLAG_YOSHI_MOUTH_A) != 0;

    if (held) {
        if (mState->mExecute != 0)
            (this->*(mState->mExecute))();
        return 1;
    }

    {
        int dying = (flags & MFLAG_YOSHI_MOUTH_B) != 0;
        if (dying)
            return 1;
    }

    if (IsTooFarAwayFromPlayer(FX32_CONST(1500))) {
        if (mJumps != 0)
            MarkForDestruction();
        return 1;
    }

    DecIfAbove0_Short(&mStateTimer);

    {
        u32 otherID = mdCcAc_c.otherOwner;
        if (otherID != 0) {
            if ((mdCcAc_c.hitFlags & DCC_YOSHI_TONGUE) == 0) {
                daPly_c *other = static_cast<daPly_c *>(dActor_c::FindWithID(otherID));
                if (other != 0) {
                    if (IsPlayerActor(other))
                        other->Burn();
                }
            } else {
                mdCcAc_c.flags |= DCC_DISABLED;
            }
        }
    }

    if (mState->mExecute != 0)
        (this->*(mState->mExecute))();

    UpdatePos(&mdCcAc_c);

    if (mVertAccel != 0)
        UpdateWMClsn(mWithMeshClsn, 0);

    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daBbl_c::Render() {
    return 1;
}

void daBbl_c::OnPendingDestroy() {}

int daBbl_c::CleanupResources() {
    return 1;
}

int daBbl_c::SetState(State *state) {
    mState = state;

    State *entered = mState;
    if (entered->mEnter == 0)
        return 1;
    return (this->*(entered->mEnter))();
}

int daBbl_c::EnterFountain() {
    mHorzSpeed = 0;
    mStateTimer = BBL_FOUNTAIN_WAIT;
    return 1;
}

int daBbl_c::ExecuteFountain() {
    if (mStateTimer == 0) {
        mStateTimer = BBL_FOUNTAIN_WAIT;
        Vector3 spawnPos(mPos.x, mPos.y + FX32_CONST(120), mPos.z);
        dActor_c::Spawn(ACTOR_BUBBLE, 0, spawnPos, &mPrevAngle, mAreaId, -1);
    }
    return 1;
}

int daBbl_c::EnterJump() {
    mHorzSpeed = 0;
    mSpeed.y = FX32_CONST(20);
    mStateTimer = BBL_JUMP_TIME;
    return 1;
}

int daBbl_c::ExecuteJump() {
    if (mWithMeshClsn.IsOnGround() != 0) {
        if (mHorzSpeed == 0) {
            mHorzSpeed = FX32_CONST(22);
            mSpeed.y = FX32_CONST(50);
        } else {
            ApproachLinear(mHorzSpeed, FX32_CONST(8), FX32_CONST(3));
            mSpeed.y = mSpeed.y * -7 / 10 ;
        }
    }
    mFireParticle = Particle::System::New(mFireParticle, kPtclLavaBubbleFlame, mPos.x,
                                          mPos.y + FX32_CONST(55), mPos.z, 0, 0);
    mSmokeParticle = Particle::System::New(mSmokeParticle, kPtclLavaBubbleSmoke, mPos.x,
                                           mPos.y + FX32_CONST(55), mPos.z, 0, 0);
    if (mStateTimer == 0)
        MarkForDestruction();
    return 1;
}

daBbl_c::State sFountainState = {
    &daBbl_c::EnterFountain,
    &daBbl_c::ExecuteFountain,
};
daBbl_c::State sJumpState = {
    &daBbl_c::EnterJump,
    &daBbl_c::ExecuteJump,
};
