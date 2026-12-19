#include "game/actors/trigger/block_item_tag.h"
#include "game/game_common.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/game_actor.h"
#include "game/actors/object/brick_block.h"
#include "engine/model/model_simple.h"
#include "game/actors/item/koopa_shell.h"
#include "game/actors/item/power_star.h"
#include "game/actors/item/star_marker.h"
#include "engine/math/calc.h"

#define OBJ_BLOCK_ITEM_TAG_SPAWN_KOOPA_SHELL_DESPAWN_TIMER_FRAMES 180

#define OBJ_BLOCK_ITEM_TAG_STAR_ID_PARAM_MASK 0x7f
#define OBJ_BLOCK_ITEM_TAG_STAR_ID_UNSET 0x7f
#define OBJ_BLOCK_ITEM_TAG_MARKER_PARAM 0x50
#define OBJ_BLOCK_ITEM_TAG_SILVER_STAR_FLAG 0x10

#define ACTOR_SILVER_STAR 179
#define ACTOR_STARBASE 180
#define ACTOR_ONEUPKINOKO 276
#define ACTOR_SCALEUP_KINOKO 277
#define ACTOR_SHELL 285

enum daObjBlockItemTag_c_ActorId {
    ACTOR_BLOCK_L = 15,
    ACTOR_DP_BLOCK_L = 16,
    ACTOR_BLOCK_LL = 17,
    ACTOR_BLK_OKINOKO_TAG = 321,
    ACTOR_BLK_SKINOKO_TAG = 322,
    ACTOR_BLK_GNSHELL_TAG = 323,
    ACTOR_BLK_SLVSTAR_TAG = 324,
};

extern ModelFile gOneUpMushroomModelFile;
extern ModelFile gScaleUpKinokoModelFile;
extern ModelFile gShellGreenModelFile;

#define ITEM_TAG_ACTION_ONE_UP 0
#define ITEM_TAG_ACTION_MEGA_MUSHROOM 1
#define ITEM_TAG_ACTION_KOOPA_SHELL 2
#define ITEM_TAG_ACTION_SILVER_STAR 3

extern const s32 sBlockItemTagSpawnHeights[4] = {0x64000, 0x64000, 0xa000, 0x64000};

typedef void (daObjBlockItemTag_c::*ItemTagAction)();
extern ItemTagAction sBlockItemTagActions[];

extern void LoadSilverStarAndNumber();

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

#pragma defer_codegen off

daObjBlockItemTag_c::~daObjBlockItemTag_c() {}

void daObjBlockItemTag_c::GetSpawnPos(Vector3 &destination, daObjBlockItemTag_c &tag) {
    u8 index = tag.mActionIndex;
    s32 z = tag.mPos.z;
    s32 y = tag.mPos.y + sBlockItemTagSpawnHeights[index];
    s32 x = tag.mPos.x;

    destination.x = x;
    destination.y = y;
    destination.z = z;
}

void daObjBlockItemTag_c::SpawnKoopaShell() {
    Vector3 spawnPos;
    GetSpawnPos(spawnPos, *this);
    dActor_c *shell = Spawn(ACTOR_SHELL, 0, spawnPos, 0, mAreaId, -1);
    if (shell)
        ((daShl_c *)shell)->mDespawnTimer = OBJ_BLOCK_ITEM_TAG_SPAWN_KOOPA_SHELL_DESPAWN_TIMER_FRAMES;
}

void daObjBlockItemTag_c::SpawnMegaMushroom() {
    Vector3 spawnPos;
    GetSpawnPos(spawnPos, *this);
    Spawn(ACTOR_SCALEUP_KINOKO, 0, spawnPos, 0, mAreaId, -1);
}

void daObjBlockItemTag_c::SpawnOneUpMushroom() {
    Vector3 spawnPos;
    GetSpawnPos(spawnPos, *this);
    Spawn(ACTOR_ONEUPKINOKO, 0, spawnPos, 0, mAreaId, -1);
}

void daObjBlockItemTag_c::SpawnSilverStar() {
    Vector3 spawnPos;
    dActor_c *starMarker;
    dActor_c *silverStar;

    UntrackStar(mTrackStarID);
    GetSpawnPos(spawnPos, *this);
    starMarker = Spawn(ACTOR_STARBASE, OBJ_BLOCK_ITEM_TAG_MARKER_PARAM, spawnPos, 0, mAreaId, -1);
    silverStar = Spawn(ACTOR_SILVER_STAR, mStarID | OBJ_BLOCK_ITEM_TAG_SILVER_STAR_FLAG, spawnPos, 0, mAreaId, -1);
    if (starMarker == 0)
        return;
    if (silverStar == 0)
        return;

    ((daStar_c *)silverStar)->mMarkerID = starMarker->uniqueID;
    ((daStarBase_c *)starMarker)->LinkSilverStarAndStarMarker((daStar_c *)silverStar);
}

int daObjBlockItemTag_c::CleanupResources() {
    switch (actorID) {
    case ACTOR_BLK_OKINOKO_TAG:
        gOneUpMushroomModelFile.Release();
        break;
    case ACTOR_BLK_SKINOKO_TAG:
        gScaleUpKinokoModelFile.Release();
        break;
    case ACTOR_BLK_GNSHELL_TAG:
        gShellGreenModelFile.Release();
        break;
    case ACTOR_BLK_SLVSTAR_TAG:
        UnloadSilverStarAndNumber();
        break;
    }
    return 1;
}

int daObjBlockItemTag_c::Behavior() {
    if (mIsAttached == 0) {
        dActor_c *block;
        for (block = dActor_c::Next(0); block != 0; block = dActor_c::Next(block)) {
            if (IsActorID(block, ACTOR_DP_BLOCK_L) || IsActorID(block, ACTOR_BLOCK_L) || IsActorID(block, ACTOR_BLOCK_LL)) {
                if (Vec3_Dist(&mPos, &block->mPos) < FX32_CONST(50)) {
                    ((daObjBlockL_c *)block)->mLinkedActor = this;
                    mIsAttached = 1;
                    return 1;
                }
            }
        }

        if (block == 0) {
            MarkForDestruction();
            return 1;
        }
    }

    if (mActionPending != 0) {
        int index = mActionIndex;
        (this->*sBlockItemTagActions[index])();
        MarkForDestruction();
    }
    return 1;
}

int daObjBlockItemTag_c::InitResources() {
    mStarID = param1 & OBJ_BLOCK_ITEM_TAG_STAR_ID_PARAM_MASK;
    if (mStarID == OBJ_BLOCK_ITEM_TAG_STAR_ID_UNSET)
        mStarID = 0;

    switch (actorID) {
    case ACTOR_BLK_OKINOKO_TAG:
        mActionIndex = ITEM_TAG_ACTION_ONE_UP;
        dExtSimpleModel_c::LoadFile(gOneUpMushroomModelFile);
        break;
    case ACTOR_BLK_SKINOKO_TAG:
        mActionIndex = ITEM_TAG_ACTION_MEGA_MUSHROOM;
        dExtSimpleModel_c::LoadFile(gScaleUpKinokoModelFile);
        break;
    case ACTOR_BLK_GNSHELL_TAG:
        mActionIndex = ITEM_TAG_ACTION_KOOPA_SHELL;
        dExtSimpleModel_c::LoadFile(gShellGreenModelFile);
        break;
    case ACTOR_BLK_SLVSTAR_TAG:
        mActionIndex = ITEM_TAG_ACTION_SILVER_STAR;

        mTrackStarID = TrackStar((u8)mStarID, 1);
        LoadSilverStarAndNumber();
        break;
    }
    return 1;
}

daObjBlockItemTag_c *daObjBlockItemTag_c_classInit_BLK_SLVSTAR_TAG() {
    return new daObjBlockItemTag_c();
}

daObjBlockItemTag_c *daObjBlockItemTag_c_classInit_BLK_GNSHELL_TAG() {
    return new daObjBlockItemTag_c();
}

daObjBlockItemTag_c *daObjBlockItemTag_c_classInit_BLK_SKINOKO_TAG() {
    return new daObjBlockItemTag_c();
}

daObjBlockItemTag_c *daObjBlockItemTag_c_classInit_BLK_OKINOKO_TAG() {
    return new daObjBlockItemTag_c();
}

ItemTagAction sBlockItemTagActions[4] = {
    &daObjBlockItemTag_c::SpawnOneUpMushroom, &daObjBlockItemTag_c::SpawnMegaMushroom,
    &daObjBlockItemTag_c::SpawnKoopaShell, &daObjBlockItemTag_c::SpawnSilverStar};
