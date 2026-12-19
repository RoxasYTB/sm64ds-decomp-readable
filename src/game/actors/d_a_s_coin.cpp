//cpp
/* Secret Coin (SECRET_COIN 329) -- ov002/daSCoin_c, named by its RTTI. Collecting all five coins of a group spawns POWER_STAR
 * at the STARBASE marker with the same mStarID.
 *
 * Function order is the reverse of the ROM's: mwccarm 2004/b56 emits one
 * .text section per function in reverse source order.
 *
 * D1 daSCoin_c size 0x30,
 * D0 daSCoin_c size 0x44; no destructor body in this TU.
 *
 * NOTES:
 * - SpawnStar copies the marker's position through an int * at its mPos.x:
 *   member reads (marker->mPos.x, ...) and a Vector3 copy
 *   (init, ctor or assignment) are 4 bytes short. The ROM materializes
 *   &marker->mPos first; a `const Vector3 &` local to it matches, but that
 *   only moves the pin.
 * - LinkToBlock's ID tests go through the int-returning HasActorID: a
 *   direct `actorID == id` in the for/else-if loop size-DIFFs.
 * - gNumberModelFile (an ov002 ModelFile handle) and Sound_PlayBank2_2D
 *   (the no-position jingle player, id 0x25 here) have no recovered names.
 */

#include "daSCoin_c.h"
#include "SpawnInfo.h"
#include "SharedFilePtr.h"
#include "dExtSimpleModel_c.h"
#include "daStar_c.h"
#include "daStarBase_c.h"
#include "daObjHatenaBlock_c.h"
#include "daObjPushblock_c.h"
#include "Sound.h"
#include "math/CalcLib.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define S_COIN_COLLECT_DEATH_TIMER_FRAMES 30

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define S_COIN_STAR_ID_PARAM_MASK 0xf
#define S_COIN_GROUP_ID_PARAM_SHIFT 8
#define S_COIN_GROUP_ID_PARAM_MASK 0xf
#define S_COIN_GROUP_ANY_ORDER 0xf /* group id of a coin that may be collected out of order, and that leads its set like group 0 */
#define S_COIN_ROLE_LEADER 1 /* mGroupRole values: the leader keeps the tally... */
#define S_COIN_ROLE_FOLLOWER 2 /* ...the others point at it through mLeaderUniqueID */
#define S_COIN_SET_SIZE 5 /* coins to collect to get the star */
#define S_COIN_STAR_NO_MARKER 0x40 /* star spawn param bit: no map marker (AddStarMarker is called instead) */

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_HATENA_BLOCK 20
#define ACTOR_ITEM_BLOCK 21
#define ACTOR_STAR 178
#define ACTOR_STARBASE 180
#define ACTOR_PUSHBLOCK 192
#define ACTOR_SECRET_COIN 329

extern ModelFile gNumberModelFile;

/* int-returning, so the ROM materializes the 0/1 of each ID test before
 * branching on it; a direct `actorID == id` does not. */
static inline int HasActorID(dActor_c *actor, unsigned int id) {
    return actor->actorID == id;
}

daSCoin_c *daSCoin_c_classInit() {
    return new daSCoin_c();
}

extern "C" SpawnInfo<daSCoin_c> g_profile_SECRET_COIN = {
    daSCoin_c_classInit, 0x0149,     0x014a,     0x00000000,
    0x00000000,          0x00320000, 0x01f40000, 0x00050000};

s32 daSCoin_c::InitResources()
{
    mdCcAc_c.Init(this, FX32_CONST(100), FX32_CONST(64), DCC_CHAR_MOVEMENT | DCC_PLAYER_INTERACT, 0);
    mStarID = param1 & S_COIN_STAR_ID_PARAM_MASK;
    mGroupId = (param1 >> S_COIN_GROUP_ID_PARAM_SHIFT) & S_COIN_GROUP_ID_PARAM_MASK;
    mGroupRole = 0;
    mLeaderUniqueID = 0;
    mCollectedCount = 0;
    mDeathTimer = 0;
    dExtSimpleModel_c::LoadFile(gNumberModelFile);
    return 1;
}

s32 daSCoin_c::Behavior()
{
    if (mDeathTimer) {
        if (DecIfAbove0_Byte(&mDeathTimer) == 0) {
            SpawnStar();
            MarkForDestruction();
        }
        return 1;
    }
    if (mGroupRole == 0) {
        u8 group = mGroupId;
        if (group == 0 || group == S_COIN_GROUP_ANY_ORDER) {
            mGroupRole = S_COIN_ROLE_LEADER;
            mLeaderUniqueID = uniqueID;
            daSCoin_c *other = 0;
            for (;;) {
                other = (daSCoin_c *)dActor_c::FindWithActorID(ACTOR_SECRET_COIN, other);
                if (other == 0) break;
                if (other != this) {
                    other->mGroupRole = S_COIN_ROLE_FOLLOWER;
                    other->mLeaderUniqueID = uniqueID;
                }
            }
        }
    }
    if (mGroupRole == S_COIN_ROLE_LEADER && mCollectedCount == S_COIN_SET_SIZE) {
        MarkForDestruction();
        return 1;
    }
    LinkToBlock();
    if (mdCcAc_c.otherOwner) {
        Collect();
    }
    mdCcAc_c.Clear();
    if (mClsnDisabled == 0) {
        mdCcAc_c.Update();
    }
    return 1;
}

s32 daSCoin_c::CleanupResources()
{
    gNumberModelFile.Release();
    return 1;
}

/* Finds the STARBASE whose mStarID equals this group's and spawns POWER_STAR
 * (0xb2) 0x12c000 above its position, then calls AddStarMarker on it.
 * Returns without spawning when there is no such marker. */
void daSCoin_c::SpawnStar()
{
    daStarBase_c *marker = 0;
    for (;;) {
        marker = (daStarBase_c *)dActor_c::FindWithActorID(ACTOR_STARBASE, marker);
        if (marker == 0) return;
        if (mStarID == marker->mStarID) {
            int *base = &marker->mPos.x;
            Vector3 pos;
            pos.x = base[0];
            pos.y = base[1];
            pos.z = base[2];
            pos.y += FX32_CONST(300);
            daStar_c *star = (daStar_c *)dActor_c::Spawn(
                ACTOR_STAR, mStarID | S_COIN_STAR_NO_MARKER, pos, 0, mAreaId, -1);
            if (star != 0) {
                star->AddStarMarker();
            }
            return;
        }
    }
}

/* Runs once (mBlockScanDone guards it). Looks through the actor list for a
 * HATENA_BLOCK (0x14), ITEM_BLOCK (0x15) or PUSHBLOCK (0xc0) closer than
 * 0xc8000 to this coin; on a hit it disables the touch collider and stores
 * itself in the block's held/linked slot. The block collects the coin when
 * it pops. */
void daSCoin_c::LinkToBlock()
{
    if (mBlockScanDone != 0) return;
    for (dActor_c *other = dActor_c::Next(0); other != 0; other = dActor_c::Next(other)) {
        if (HasActorID(other, ACTOR_HATENA_BLOCK) || HasActorID(other, ACTOR_ITEM_BLOCK)) {
            if (Vec3_Dist(&mPos, &other->mPos) < FX32_CONST(200)) {
                mClsnDisabled = 1;
                ((daObjHatenaBlock_c *)other)->mHeldActor = this;
                break;
            }
        } else if (HasActorID(other, ACTOR_PUSHBLOCK)) {
            if (Vec3_Dist(&mPos, &other->mPos) < FX32_CONST(200)) {
                mClsnDisabled = 1;
                ((daObjPushblock_c *)other)->mLinkedActor = this;
                break;
            }
        }
    }
    mBlockScanDone = 1;
}

/* Collection handler. Finds the group leader by mLeaderUniqueID; unless this
 * coin is mGroupId 0xf, its mGroupId must equal the leader's mCollectedCount.
 * Plays Sound_PlayBank2_2D(NCS_SE_SYS_SECRETPOINT), bumps the leader's count, spawns the count as a
 * number, and marks the collider flags. The fifth collection starts this
 * coin's mDeathTimer at 0x1e frames; otherwise a mGroupRole 2 coin destroys
 * itself. */
void daSCoin_c::Collect()
{
    daSCoin_c *leader = (daSCoin_c *)dActor_c::FindWithID(mLeaderUniqueID);
    if (!leader) return;
    if (mGroupId != S_COIN_GROUP_ANY_ORDER && mGroupId != leader->mCollectedCount) return;
    Sound_PlayBank2_2D(NCS_SE_SYS_SECRETPOINT);
    leader->mCollectedCount++;
    {
        Vector3 v = mPos;
        SpawnNumber(v, leader->mCollectedCount, false, 0, 0);
    }
    mdCcAc_c.flags |= DCC_DISABLED;
    if (leader->mCollectedCount == S_COIN_SET_SIZE) {
        mDeathTimer = S_COIN_COLLECT_DEATH_TIMER_FRAMES;
        return;
    }
    if (mGroupRole != S_COIN_ROLE_FOLLOWER) return;
    MarkForDestruction();
}
