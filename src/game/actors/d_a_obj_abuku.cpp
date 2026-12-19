//cpp
/* Production translation unit for ov002/daObjAbuku_c (bubbles).
 *
 * RTTI _ZTI12daObjAbuku_c names daObjAbuku_c; overlay_actors.md maps profile
 * BUBBLE (291). Not daObjLava_c / LAVA_BUBBLE (#2513).
 *
 * mwccarm 2004/b56 emits one .text section per function in reverse source
 * order. Keep the ROM-high factory first. The inline destructor in
 * daObjAbuku_c.h emits retail D1 then D0 and no D2. ROM order:
 *   D1, D0, Pop, IsNearWaterSurface, Behavior, InitResources,
 *   daObjAbuku_c_classInit.
 *
 * Notes:
 * - The sway is FX_CosIdx((u16)mSwayAngle >> 4): an s16 angle, sign-extended
 *   by the increment and re-read zero-extended for the index.
 * - g_profile_OBJ_ABUKU is a SpawnInfo, the shared 0x1c actor-profile
 *   layout. The manifest proves the descriptor,
 *   then deadstrip-discards it (canonical home outside .text).
 * - The actorID == 0xbf int-then-if is kept in matched form: a plain
 *   `if` compiles to a different body.
 */

#include "daObjAbuku_c.h"
#include "SpawnInfo.h"
#include "dBgCh_Gnd.h"
#include "daPly_c.h"
#include "Sound.h"
#include "nitro/fx/fx.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_ABUKU_INIT_RESOURCES_LIFE_TIMER_FRAMES 300
#define OBJ_ABUKU_DRIFT_DECEL 0x332 /* ApproachLinear step of mDriftSpeed toward 6.0 per frame, fx32 (about 0.2) */
#define OBJ_ABUKU_HEAL_AMOUNT 0x300 /* daPly_c::Heal amount (a coin heals 0x100) */

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjAbuku_c_ActorId {
    ACTOR_PLAYER = 191,
};

/* arm9 C helpers with no shared header. */
int SurfaceInfo_TestFlag0x20(int *p);

/* -------------------------------------------------------------------------- */
daObjAbuku_c *daObjAbuku_c_classInit() {
    return new daObjAbuku_c();
}

extern "C" SpawnInfo<daObjAbuku_c> g_profile_OBJ_ABUKU = {
    daObjAbuku_c_classInit, 0x0123, 0x00a1, 0, 0x00060000, 0x00200000, 0x01000000, 0};

/* -------------------------------------------------------------------------- */
int daObjAbuku_c::InitResources() {
    mdCcAc_c.Init(this, FX32_CONST(150), FX32_CONST(150), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, 0);
    mLifeTimer = OBJ_ABUKU_INIT_RESOURCES_LIFE_TIMER_FRAMES;
    return 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

/* -------------------------------------------------------------------------- */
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

/* -------------------------------------------------------------------------- */
/* Water probe cast down from 500 units above the bubble: it hits only once
   the surface is within that reach, and the bubble pops there. */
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

/* -------------------------------------------------------------------------- */
void daObjAbuku_c::Pop() {
    Sound::PlayBank3(NCS_SE_SCT_BIGBUBBLE, mCamSpacePos);
    Particle::System::NewSimple(kPtclAbukuPop, mPos.x, mPos.y, mPos.z);
    MarkForDestruction();
}
