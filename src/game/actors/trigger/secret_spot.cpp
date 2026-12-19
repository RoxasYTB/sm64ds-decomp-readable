#include "game/actors/trigger/secret_spot.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_simple.h"
#include "game/actors/item/power_star.h"
#include "game/actors/item/star_marker.h"
#include "game/actors/object/question_block.h"
#include "game/actors/object/push_block.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define S_COIN_COLLECT_DEATH_TIMER_FRAMES 30

#define S_COIN_STAR_ID_PARAM_MASK 0xf
#define S_COIN_GROUP_ID_PARAM_SHIFT 8
#define S_COIN_GROUP_ID_PARAM_MASK 0xf
#define S_COIN_GROUP_ANY_ORDER 0xf
#define S_COIN_ROLE_LEADER 1
#define S_COIN_ROLE_FOLLOWER 2
#define S_COIN_SET_SIZE 5
#define S_COIN_STAR_NO_MARKER 0x40

#define ACTOR_HATENA_BLOCK 20
#define ACTOR_ITEM_BLOCK 21
#define ACTOR_STAR 178
#define ACTOR_STARBASE 180
#define ACTOR_PUSHBLOCK 192
#define ACTOR_SECRET_COIN 329

extern ModelFile gNumberModelFile;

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
