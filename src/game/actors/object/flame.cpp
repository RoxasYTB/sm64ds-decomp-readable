#include "game/actors/object/flame.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"

#define OBJ_FIRE_BEHAVIOR_DISAPPEAR_TIMER_FRAMES 30

#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000
#define MFLAG_SPAT_OUT 0x80000

enum daObjFire_c_ActorId {
    ACTOR_PLAYER = 191,
    ACTOR_OBJ_BLUE_FIRE = 317,
};

static inline int IsBlueFlame(dActor_c *actor) {
    return actor->actorID == ACTOR_OBJ_BLUE_FIRE;
}

static inline int IsBeingEaten(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

daObjFire_c *daObjFire_c_classInit_OBJ_RED_FIRE() {
    return new daObjFire_c();
}

daObjFire_c *daObjFire_c_classInit_OBJ_BLUE_FIRE() {
    return new daObjFire_c();
}

extern "C" SpawnInfo<daObjFire_c> g_profile_OBJ_RED_FIRE = {
    daObjFire_c_classInit_OBJ_RED_FIRE,
    0x013c,
    0x013a,
    0x00800003,
    0x00000000,
    0x00100000,
    0x01000000,
    0x00000000,
};

extern "C" SpawnInfo<daObjFire_c> g_profile_OBJ_BLUE_FIRE = {
    daObjFire_c_classInit_OBJ_BLUE_FIRE,
    0x013d,
    0x013b,
    0x00800003,
    0x00000000,
    0x00100000,
    0x02000000,
    0x00000000,
};

s32 daObjFire_c::OnYoshiTryEat() {
    return YOSHI_EAT_FIRE;
}

void daObjFire_c::OnTurnIntoEgg(daPly_c &player) {}

int daObjFire_c::InitResources() {
    mdCcAc_c.Init(this, FX32_CONST(65), FX32_CONST(65), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_YOSHI_TONGUE);
    mFlamePos.x = mPos.x;
    mFlamePos.y = mPos.y;
    mFlamePos.z = mPos.z;
    return 1;
}

int daObjFire_c::Behavior() {
    Vector3 pos;
    Vector3 particlePos;
    Vector3 dust;

    pos.x = mFlamePos.x;
    pos.y = mFlamePos.y;
    pos.z = mFlamePos.z;
    pos.y += FX32_CONST(50);

    if (DecIfAbove0_Byte(&mDisappearTimer) != 0) {
        mdCcAc_c.Clear();
        if (mDisappearTimer == 1) {
            dust.x = pos.x;
            dust.y = pos.y;
            dust.z = pos.z;
            DisappearPoofDustAt(dust);
        }
        return 1;
    }

    mPos.x = mFlamePos.x;
    mPos.y = mFlamePos.y;
    mPos.z = mFlamePos.z;
    mFlags &= ~(MFLAG_YOSHI_MOUTH_B | MFLAG_SPAT_OUT);

    if (IsBlueFlame(this))
        Particle::System::NewBlueFlame(pos.x, pos.y, pos.z);
    else
        Particle::System::NewRedFlame(pos.x, pos.y, pos.z);

    if (IsBeingEaten(this)) {
        mDisappearTimer = OBJ_FIRE_BEHAVIOR_DISAPPEAR_TIMER_FRAMES;
        particlePos.x = mFlamePos.x;
        particlePos.y = mFlamePos.y;
        particlePos.z = mFlamePos.z;
        particlePos.y -= FX32_CONST(27);
        Particle::System::NewSimple(kPtclFlameOutPuff, particlePos.x, particlePos.y, particlePos.z);
    }

    {
        int id = mdCcAc_c.otherOwner;
        if (id != 0) {
            dActor_c *actor = FindWithID(id);
            if (actor != 0) {
                if (IsPlayerActor(actor)) {
                    if ((mdCcAc_c.hitFlags & DCC_YOSHI_TONGUE) == 0) {
                        ((daPly_c *)actor)->Burn();
                    }
                }
            }
        }
    }

    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}
