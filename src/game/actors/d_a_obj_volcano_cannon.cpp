//cpp
/**
 * Lethal Lava Land's volcano flame (daObj_volcanoCannon_c).
 *
 * immediately after daObjFlMaruta_c.
 * CheckPlayerHit burns Mario; ExecuteFly and EnterFly are the one state's
 * behavior and init, bound by the member-pointer constants
 * sVolcanoCannonExecuteFlyPmf and sVolcanoCannonEnterFlyPmf.
 *
 * _ZTS21daObj_volcanoCannon_c. _ZTI21daObj_volcanoCannon_c
 * _ZTI21daObj_volcanoCannon_c. _ZTV21daObj_volcanoCannon_c.
 * Key function is the out-of-line destructor: D1, D0
 * (daObj_volcanoCannon_c::~daObj_volcanoCannon_c), under defer_codegen off. D2 is not in the ROM.
 */

#include "SpawnInfo.h"
#include "decl_Actor.h"
#include "Particle__System.h"
#include "decl_ActorBase.h"
#include "decl_Platform.h"
#include "decl_dCcAc_c.h"
#include "decl_common.h"
#include "math/CalcLib.h"

#include "daObj_volcanoCannon_c.h"
#include "daObjFl_Ring_c.h"
#include "daPly_c.h"
#include "LevelRng.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_VOLCANO_CANNON_DIRECTION_MASK 0xf /* flight heading: one of 16 directions, DEG(22.5) apart */
#define OBJ_VOLCANO_CANNON_HORZ_SPEED_RANDOM_MASK 0x1f /* horizontal speed: 20 + 0..31 units per frame */
#define OBJ_VOLCANO_CANNON_HORZ_SPEED_MIN 0x14
#define OBJ_VOLCANO_CANNON_VERT_SPEED_RANDOM_MASK 0x3f /* vertical speed: 40 + 0..63 units per frame */
#define OBJ_VOLCANO_CANNON_VERT_SPEED_MIN 0x28
#define OBJ_VOLCANO_CANNON_PTCL_FLY 0x129 /* particle id of the trail of a flying shot (not named in ParticleIds.h) */
#define OBJ_VOLCANO_CANNON_ENTER_FLY_KILL_TIMER_FRAMES 60

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_OFF_SCREEN 0x8


/* Actor IDs, named after the ROM debug name of their profile. */
enum daObj_volcanoCannon_c_ActorId {
    ACTOR_PLAYER = 191,
};

extern "C" {

/* The state table, ov022 .bss; the definition at the end of this file
 * fills it from the two .data handler constants. One State (init + behavior). */
extern daObj_volcanoCannon_c::State sVolcanoCannonFlyState;
extern daObj_volcanoCannon_c::StateFunc sVolcanoCannonEnterFlyPmf;
extern daObj_volcanoCannon_c::StateFunc sVolcanoCannonExecuteFlyPmf;
}

/* dActor_c::mFlags bit 0x08 is written by the framework while the actor is
 * off screen. This int-returning predicate is what makes the ROM
 * materialize 0/1 before testing it. */
static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

#pragma defer_codegen off

/* One out-of-line definition; D1 and D0 in cartridge order. The body is
 * empty: vptr store, dCcAc_c member teardown and base chain from the
 * class layout; D0's deallocation is the inline operator delete. */
daObj_volcanoCannon_c::~daObj_volcanoCannon_c() {}

/* Burns Mario (actor type 0xbf) if the actor the flame's cylinder last hit
 * is Mario, then retires itself. */
void daObj_volcanoCannon_c::CheckPlayerHit() {
    if (mCylinderClsn.otherOwner == 0)
        return;
    daPly_c *player = static_cast<daPly_c *>(dActor_c::FindWithID(mCylinderClsn.otherOwner));
    if (player == 0)
        return;
    unsigned int isPlayer = ((dActor_c *)player)->actorID == ACTOR_PLAYER;
    if (isPlayer == 0)
        return;
    player->Burn();
    MarkForDestruction();
}

/* The state's behavior handler, bound through sVolcanoCannonExecuteFlyPmf.
 * The flame dies once it falls below mKillPosY or mKillTimer runs out. */
int daObj_volcanoCannon_c::ExecuteFly() {
    int y = mPos.y;
    int killY = mKillPosY;
    if (y < killY) {
        MarkForDestruction();
        return 1;
    }
    unsigned short timer = mKillTimer;
    if (timer == 0) {
        MarkForDestruction();
        return 1;
    }
    CheckPlayerHit();
    return 1;
}

/* The state's init handler, bound through sVolcanoCannonEnterFlyPmf.
 * Launches the flame: a 0x3c kill timer, a random heading, and randomised
 * horizontal and vertical speed in 12-bit fixed point, under a -4.0 gravity. */
int daObj_volcanoCannon_c::EnterFly() {
    unsigned int r = (unsigned int)RandomIntInternal(&gActorRng.value) >> 8;
    mKillTimer = OBJ_VOLCANO_CANNON_ENTER_FLY_KILL_TIMER_FRAMES;
    mPrevAngle.y = (short)((r & OBJ_VOLCANO_CANNON_DIRECTION_MASK) << 0xc);
    mHorzSpeed = (r & OBJ_VOLCANO_CANNON_HORZ_SPEED_RANDOM_MASK) + OBJ_VOLCANO_CANNON_HORZ_SPEED_MIN;
    mHorzSpeed <<= 0xc;
    mVertAccel = -FX32_CONST(4);
    mSpeed.y = (r & OBJ_VOLCANO_CANNON_VERT_SPEED_RANDOM_MASK) + OBJ_VOLCANO_CANNON_VERT_SPEED_MIN;
    mSpeed.y <<= 0xc;
    return 1;
}

/* The state record contains two pointer-to-member callbacks; the
 * transition stores the record and runs its init. */
int daObj_volcanoCannon_c::ChangeState(State *state) {
    mState = state;
    if (mState->init == 0)
        return 1;
    return (this->*mState->init)();
}

/* Vtable slot 3. Hands its slot back to the daObjFl_Ring_c that spawned
 * it, by decrementing the ring's live-flame count.
 * mSpawner is null for a flame that was never registered. */
int daObj_volcanoCannon_c::CleanupResources() {
    if (mSpawner)
        ((daObjFl_Ring_c *)mSpawner)->mSpawnCount -= 1;
    return 1;
}

int daObj_volcanoCannon_c::Behavior() {
    DecIfAbove0_Short(&mKillTimer);
    if (mState->behavior != 0)
        (this->*mState->behavior)();
    UpdatePos(&mCylinderClsn);
    mCylinderClsn.Clear();
    mCylinderClsn.Update();
    if (!IsOffScreen(this)) {
        mParticleID =
            Particle::System::NewCleanParticle(mParticleID, OBJ_VOLCANO_CANNON_PTCL_FLY, mPos.x, mPos.y, mPos.z, 0);
    }
    return 1;
}

int daObj_volcanoCannon_c::InitResources() {
    mTerminalVelocity = -FX32_CONST(200);
    mCylinderClsn.Init(this, FX32_CONST(30), FX32_CONST(30), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    ChangeState(&sVolcanoCannonFlyState);
    return 1;
}

daObj_volcanoCannon_c *daObj_volcanoCannon_c_classInit(void) {
    return new daObj_volcanoCannon_c;
}

/* Static-init global (was the handwritten cannon initializer). The state
 * table is plain-copied from the ROM constants in retail order. */
daObj_volcanoCannon_c::State sVolcanoCannonFlyState = {sVolcanoCannonEnterFlyPmf, sVolcanoCannonExecuteFlyPmf};

extern "C" SpawnInfo<daObj_volcanoCannon_c> g_profile_OBJ_VOLCANO_CANNON = {
    daObj_volcanoCannon_c_classInit,
    243,
    101,
    0x00000002,
    0x00010000,
    0x00060000,
    ACTOR_UPDATE_MASK_STAR_CUTSCENE,
    0x00000000};

#pragma explicit_zero_data on
extern "C" u32 sVolcanoCannonZeroData[2] = {0, 0};
#pragma explicit_zero_data off
