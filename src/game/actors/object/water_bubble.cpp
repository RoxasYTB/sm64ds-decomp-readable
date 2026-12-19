#include "game/actors/object/water_bubble.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define OBJ_ABUKU_INIT_RESOURCES_LIFE_TIMER_FRAMES 300
#define OBJ_ABUKU_DRIFT_DECEL 0x332
#define OBJ_ABUKU_HEAL_AMOUNT 0x300

enum daObjAbuku_c_ActorId {
    ACTOR_PLAYER = 191,
};

int SurfaceInfo_TestFlag0x20(int *p);

daObjAbuku_c *daObjAbuku_c_classInit() {
    return new daObjAbuku_c();
}

extern "C" SpawnInfo<daObjAbuku_c> g_profile_OBJ_ABUKU = {
    daObjAbuku_c_classInit, 0x0123, 0x00a1, 0, 0x00060000, 0x00200000, 0x01000000, 0};

int daObjAbuku_c::InitResources() {
    mdCcAc_c.Init(this, FX32_CONST(150), FX32_CONST(150), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, 0);
    mLifeTimer = OBJ_ABUKU_INIT_RESOURCES_LIFE_TIMER_FRAMES;
    return 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

int daObjAbuku_c::Behavior() {
    mSwayAngle += DEG(5.625);
    mHorzSpeed = FX_MUL(mDriftSpeed, FX_CosIdx((u16)mSwayAngle >> 4));
    ApproachLinear(mDriftSpeed, FX32_CONST(6), OBJ_ABUKU_DRIFT_DECEL);
    UpdatePos((dCc_c *)0);
    unsigned int id = mdCcAc_c.otherOwner;
    if (id) {
        dActor_c *found = dActor_c::FindWithID(id);
        if (found) {
            if (IsPlayerActor(found)) {
                ((daPly_c *)found)->Heal(OBJ_ABUKU_HEAL_AMOUNT);
                Pop();
            }
        }
    }
    if (DecIfAbove0_Short((unsigned short *)(&mLifeTimer)) == 0 || IsNearWaterSurface()) {
        Pop();
    }
    mParticle = Particle::System::New(mParticle, kPtclAbukuBubble, mPos.x, mPos.y, mPos.z, 0, 0);
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daObjAbuku_c::IsNearWaterSurface() {
    dBgCh_Gnd rg;
    Vector3 probe;
    rg.StartDetectingWater();
    int x = mPos.x;
    int y = mPos.y;
    int z = mPos.z;
    int yk = y + FX32_CONST(500);
    probe.x = x;
    probe.y = yk;
    probe.z = z;
    rg.SetObjAndPos(probe, this);
    if (rg.DetectClsn()) {
        if (SurfaceInfo_TestFlag0x20((int *)&rg.surface)) {
            return 1;
        }
    }
    return 0;
}

void daObjAbuku_c::Pop() {
    Sound::PlayBank3(NCS_SE_SCT_BIGBUBBLE, mCamSpacePos);
    Particle::System::NewSimple(kPtclAbukuPop, mPos.x, mPos.y, mPos.z);
    MarkForDestruction();
}
