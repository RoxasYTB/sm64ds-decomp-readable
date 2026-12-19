//cpp
/**
 * Item-tag blocks: the invisible actors behind BrickBlock item blocks.
 *
 * Each tag attaches to a physical daObjBlockL_c and, once linked,
 * dispatches one of four spawn actions through the PMF table: One-Up
 * mushroom, Mega mushroom, Koopa shell, or Silver Star. The TU is
 * fourteen functions; it ends with the
 * four per-profile registry factories, each `new daObjBlockItemTag_c()`.
 *
 * Notes:
 * - LoadSilverStarAndNumber and UnloadSilverStarAndNumber are ov002 C
 *   helpers defined outside this TU.
 * - Vec3_Dist keeps a local `const void *` spelling: its header copies
 *   take Vector3 * and live in unrelated leaf headers.
 * - sBlockItemTagSpawnHeights (spawn height offsets) and the
 *   sBlockItemTagActions PMF table keep linker names; the table is also
 *   referenced by the ov002 sinit.
 */

#include "daObjBlockItemTag_c.h"
#include "common.h"
#include "decl_common.h"
#include "SharedFilePtr.h"
#include "dActor_c.h"
#include "daObjBlockL_c.h"
#include "dExtSimpleModel_c.h"
#include "daShl_c.h"
#include "daStar_c.h"
#include "daStarBase_c.h"
#include "math/CalcLib.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_BLOCK_ITEM_TAG_SPAWN_KOOPA_SHELL_DESPAWN_TIMER_FRAMES 180

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define OBJ_BLOCK_ITEM_TAG_STAR_ID_PARAM_MASK 0x7f
#define OBJ_BLOCK_ITEM_TAG_STAR_ID_UNSET 0x7f /* mStarID value read as star 0 */
#define OBJ_BLOCK_ITEM_TAG_MARKER_PARAM 0x50 /* spawnParam of the star marker */
#define OBJ_BLOCK_ITEM_TAG_SILVER_STAR_FLAG 0x10 /* or-ed into the silver star's spawnParam */

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_SILVER_STAR 179
#define ACTOR_STARBASE 180
#define ACTOR_ONEUPKINOKO 276
#define ACTOR_SCALEUP_KINOKO 277
#define ACTOR_SHELL 285

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjBlockItemTag_c_ActorId {
    ACTOR_BLOCK_L = 15,
    ACTOR_DP_BLOCK_L = 16,
    ACTOR_BLOCK_LL = 17,
    ACTOR_BLK_OKINOKO_TAG = 321,
    ACTOR_BLK_SKINOKO_TAG = 322,
    ACTOR_BLK_GNSHELL_TAG = 323,
    ACTOR_BLK_SLVSTAR_TAG = 324,
};

/* BSS file homes, one per item variant; Init loads them, Cleanup
 * releases them. */
extern ModelFile gOneUpMushroomModelFile;
extern ModelFile gScaleUpKinokoModelFile;
extern ModelFile gShellGreenModelFile;

/* mActionIndex, the index into sBlockItemTagActions. */
#define ITEM_TAG_ACTION_ONE_UP 0
#define ITEM_TAG_ACTION_MEGA_MUSHROOM 1
#define ITEM_TAG_ACTION_KOOPA_SHELL 2
#define ITEM_TAG_ACTION_SILVER_STAR 3

/* Spawn heights above the tag, indexed by mActionIndex. */
extern const s32 sBlockItemTagSpawnHeights[4] = {0x64000, 0x64000, 0xa000, 0x64000};

/* PMF action table, indexed by mActionIndex. */
typedef void (daObjBlockItemTag_c::*ItemTagAction)();
extern ItemTagAction sBlockItemTagActions[];

/* arm9 / ov002 C helpers with no shared header. */
extern void LoadSilverStarAndNumber();

/* Actor IDs 0xf, 0x10 and 0x11 are three of the daObjBlockL_c brick
 * blocks a tag can attach to. This int-returning predicate is what makes
 * the ROM materialize 0/1 before testing it. */
static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

/* Emission order is ROM order: the destructor pair must stay first.
 * Do not reorder. */
#pragma defer_codegen off

/* One out-of-line definition; mwccarm emits D1 and D0 from it, in that
 * order. D0 additionally returns the object to the actor heap through
 * dActor_c's inline operator delete. */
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

        /* Always true after the loop, but the ROM keeps the test. */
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
        /* TrackStar's star index is unsigned even though this stored byte is
         * signed at the other ROM load sites. The cast preserves the ldrb. */
        mTrackStarID = TrackStar((u8)mStarID, 1);
        LoadSilverStarAndNumber();
        break;
    }
    return 1;
}

/* The four registry factories, one per spawn profile, in ROM order.
 * Reconstructed source-style names: SM64DS proves daObjBlockItemTag_c
 * through RTTI, allocation size, vtable identity, and the BLK_SLVSTAR_TAG,
 * BLK_GNSHELL_TAG, BLK_SKINOKO_TAG and BLK_OKINOKO_TAG registry profiles;
 * later EAD lineage supplies classInit. Exact original spellings are not
 * preserved. Historical aliases: SilverStarBlockTag_Spawn,
 * GreenShellBlockTag_Spawn, MegaMushroomBlockTag_Spawn,
 * OneUpMushroomBlockTag_Spawn. */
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
