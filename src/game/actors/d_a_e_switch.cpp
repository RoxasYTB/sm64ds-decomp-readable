//cpp
/* Enemy creation and event-switch actors. The cartridge RTTI names both
 * classes; their adjacent, interleaved methods support this combined TU.
 * The original source boundary remains an inference.
 *
 * daECreate_c spawns actor 0xce when its event bit rises and hands it to
 * daBmb_c::ChaseClosestPlayer, the Bob-omb's chase start (src/game/actors/
 * d_a_bmb.cpp).
 * gBombheiModelFile is the ov002 model handle daECreate_c loads.
 */
#include "EnemySwitchTag.h"
#include "EnemySpawner.h"
#include "SharedFilePtr.h"
#include "dExtSimpleModel_c.h"
#include "Event.h"
#include "daBmb_c.h"

#define ESWITCH_EVENT_MASK 0x1f /* event bit id: param1's low five bits, or mAngle.z's */
#define ESWITCH_DEFAULT_HOLD 150
#define ESWITCH_ACTOR_BOMBHEI 0xce
#define ESWITCH_SPAWN_PARAM 4 /* spawnParam */

extern ModelFile gBombheiModelFile;

daESwitch_c *daESwitch_c_classInit() {
    return new daESwitch_c;
}

daECreate_c *daECreate_c_classInit() {
    return new daECreate_c;
}

int daESwitch_c::InitResources() {
    mdCcAc_c.Init(this, ((mAngle.x + 1) * 100) << 12 /* collision radius in units: 100 per step of mAngle.x */, ((mAngle.y + 1) * 200) << 12, DCC_CHAR_MOVEMENT, DCC_PLAYER);
    mEventID = param1 & ESWITCH_EVENT_MASK;
    mIsReusable = (param1 >> 5) & 1;
    if (mAngle.z <= 0)
        mHoldDuration = ESWITCH_DEFAULT_HOLD;
    else
        mHoldDuration = mAngle.z;
    mHoldTimer = 0;
    Event::ClearBit(mEventID);
    return 1;
}

int daECreate_c::InitResources() {
    mActorToSpawn = ESWITCH_ACTOR_BOMBHEI;
    mEventBit = mAngle.z & ESWITCH_EVENT_MASK;
    mPreviousEventBit = Event::GetBit(mEventBit);
    dExtSimpleModel_c::LoadFile(gBombheiModelFile);
    return 1;
}

int daECreate_c::CleanupResources() {
    gBombheiModelFile.Release();
    return 1;
}

int daESwitch_c::Behavior() {
    if (mHoldTimer != 0) {
        --mHoldTimer;
        if (mHoldTimer == 0) {
            mdCcAc_c.flags &= ~DCC_DISABLED;
            Event::ClearBit(mEventID);
        }
    }
    if (mdCcAc_c.otherOwner != 0) {
        mdCcAc_c.flags |= DCC_DISABLED;
        Event::SetBit(mEventID);
        if (mIsReusable != 0)
            mHoldTimer = mHoldDuration;
        else
            MarkForDestruction();
    }
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daECreate_c::Behavior() {
    if (Event::GetBit(mEventBit) && mPreviousEventBit == 0) {
        daBmb_c *actor =
            (daBmb_c *)dActor_c::Spawn(mActorToSpawn, ESWITCH_SPAWN_PARAM, mPos, &mPrevAngle, mAreaId, -1);
        if (actor != 0)
            actor->ChaseClosestPlayer();
    }
    mPreviousEventBit = Event::GetBit(mEventBit);
    return 1;
}

int daESwitch_c::CleanupResources() {
    Event::ClearBit(mEventID);
    return 1;
}
