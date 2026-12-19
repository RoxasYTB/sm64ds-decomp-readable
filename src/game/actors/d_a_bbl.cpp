//cpp

#include "daBbl_c.h"
#include "daPly_c.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "Particle__System.h"
#include "ParticleIds.h"

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191
#define ACTOR_BUBBLE 214

#define BBL_FOUNTAIN_WAIT 180
#define BBL_JUMP_TIME 135

/* The two .bss state tables. __sinit copies the .data member-pointer
 * constants into them. */
extern daBbl_c::State sFountainState;
extern daBbl_c::State sJumpState;

/* The BUBBLE profile's factory. `new` alone reproduces the body: the 0x31c
 * fBase_c::operator new call, the base C2, the vptr store and the two member
 * constructors inline -- a declared constructor would emit a `bl` the
 * factory does not have. */
daBbl_c *daBbl_c_classInit() {
    return new daBbl_c();
}

/* Yoshi is told 5 -- the reply a thing made of fire gives. */
s32 daBbl_c::OnYoshiTryEat() {
    return YOSHI_EAT_FIRE;
}

/* The spawn parameter's low bit picks the variant, inverted: bit set means
 * the fixed flame, bit clear means the jumping bubble.
 *
 * The flame gets a bare flag-1 cylinder and dActor_c's own 0x1 flag, which
 * pins it in place; the jumper gets a 50.0 x 80.0 cylinder that can be hit
 * (0x200002 / 0x8000) plus gravity and a terminal velocity. Both remember
 * where they started, and both adopt a state table before returning. */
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

/* Two early outs come first, on the two dEnemyBase_c flags that mean the
 * enemy is being held or is already dying: 0x20000 still runs the state hook
 * but skips everything else, 0x40000 skips the frame outright.
 *
 * Then the ordinary frame: destroy the actor once the player is more than
 * 1500.0 away -- but only the jumping variant, which a flame fountain
 * respawns; the fixed flame is part of the level. Count the state timer
 * down, burn whatever touched the cylinder if it is the player, run the
 * state hook, integrate position, and -- only for the variant that has
 * gravity -- collide with the mesh. */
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

/* A lava bubble has no model of its own; its two particle systems draw it,
 * and the render slot only reports success. */
int daBbl_c::Render() {
    return 1;
}

/* Empty on purpose -- the override suppresses what the base does on pending
 * destroy. */
void daBbl_c::OnPendingDestroy() {}

/* `return 1` with no release calls: daBbl_c loads no file at all, so it has
 * nothing to give back. */
int daBbl_c::CleanupResources() {
    return 1;
}

/* The state transition: adopt a table and run its enter hook once. Behavior
 * runs the execute hook of whatever table is current. */
int daBbl_c::SetState(State *state) {
    mState = state;

    State *entered = mState;
    if (entered->mEnter == 0)
        return 1;
    return (this->*(entered->mEnter))();
}

/* Enter hook of the fountain's waiting state: stop dead and wait 180 frames. */
int daBbl_c::EnterFountain() {
    mHorzSpeed = 0;
    mStateTimer = BBL_FOUNTAIN_WAIT;
    return 1;
}

/* Execute hook of the waiting state: once the 180 frames are up, spawn actor
 * 0xd6 -- the bubble that actually jumps -- 120.0 above this one, and start
 * the wait over. This is what makes the fixed flame a flame fountain. */
int daBbl_c::ExecuteFountain() {
    if (mStateTimer == 0) {
        mStateTimer = BBL_FOUNTAIN_WAIT;
        Vector3 spawnPos(mPos.x, mPos.y + FX32_CONST(120), mPos.z);
        dActor_c::Spawn(ACTOR_BUBBLE, 0, spawnPos, &mPrevAngle, mAreaId, -1);
    }
    return 1;
}

/* Enter hook of the jumping state: no horizontal drift, 20.0 straight up,
 * and a 135-frame fuse. */
int daBbl_c::EnterJump() {
    mHorzSpeed = 0;
    mSpeed.y = FX32_CONST(20);
    mStateTimer = BBL_JUMP_TIME;
    return 1;
}

/* Execute hook of the jumping state. Every landing bounces: the first gives
 * the bubble a little forward drift and a fixed hop, and each one after that
 * ramps the drift toward 8.0 and inverts seven tenths of the vertical speed,
 * so the hops decay. The fire and smoke particles are rolled forward every
 * frame 55.0 above the bubble, and the fuse the enter hook set is what
 * finally destroys it. */
int daBbl_c::ExecuteJump() {
    if (mWithMeshClsn.IsOnGround() != 0) {
        if (mHorzSpeed == 0) {
            mHorzSpeed = FX32_CONST(22);
            mSpeed.y = FX32_CONST(50);
        } else {
            ApproachLinear(mHorzSpeed, FX32_CONST(8), FX32_CONST(3));
            mSpeed.y = mSpeed.y * -7 / 10 /* keeps 70 percent, reversed */;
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

/* Declaration order is the retail __sinit order: the fountain table, then
 * the jumping table. */
daBbl_c::State sFountainState = {
    &daBbl_c::EnterFountain,
    &daBbl_c::ExecuteFountain,
};
daBbl_c::State sJumpState = {
    &daBbl_c::EnterJump,
    &daBbl_c::ExecuteJump,
};
