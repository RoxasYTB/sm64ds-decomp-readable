#include "game/actor/spawn_params.h"
#include "game/actor/actor_decls.h"
#include "engine/particle/particle_engine.h"
#include "game/actor/actor_base_decls.h"
#include "game/actor/platform_decls.h"
#include "engine/collision/hitbox_actor_decls.h"
#include "game/game_decls.h"
#include "engine/math/calc.h"

#include "game/actors/object/volcano_fire.h"
#include "game/actors/object/volcano_ring.h"
#include "game/player/player_actor.h"
#include "engine/math/course_random.h"

#define OBJ_VOLCANO_CANNON_DIRECTION_MASK 0xf
#define OBJ_VOLCANO_CANNON_HORZ_SPEED_RANDOM_MASK 0x1f
#define OBJ_VOLCANO_CANNON_HORZ_SPEED_MIN 0x14
#define OBJ_VOLCANO_CANNON_VERT_SPEED_RANDOM_MASK 0x3f
#define OBJ_VOLCANO_CANNON_VERT_SPEED_MIN 0x28
#define OBJ_VOLCANO_CANNON_PTCL_FLY 0x129
#define OBJ_VOLCANO_CANNON_ENTER_FLY_KILL_TIMER_FRAMES 60

#define MFLAG_OFF_SCREEN 0x8

enum daObj_volcanoCannon_c_ActorId {
    ACTOR_PLAYER = 191,
};

extern "C" {
extern daObj_volcanoCannon_c::State sVolcanoCannonFlyState;
extern daObj_volcanoCannon_c::StateFunc sVolcanoCannonEnterFlyPmf;
extern daObj_volcanoCannon_c::StateFunc sVolcanoCannonExecuteFlyPmf;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

#pragma defer_codegen off

daObj_volcanoCannon_c::~daObj_volcanoCannon_c() {}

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

int daObj_volcanoCannon_c::ChangeState(State *state) {
    mState = state;
    if (mState->init == 0)
        return 1;
    return (this->*mState->init)();
}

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
