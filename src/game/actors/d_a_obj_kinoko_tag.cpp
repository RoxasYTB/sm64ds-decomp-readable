//cpp
/* Genuine production translation unit for ov002/daObjKinokoTag_c.
 *
 * RTTI names daObjKinokoTag_c.
 * overlay_actors.md maps MEGA_MUSHROOM_CREATE_TAG(319) and
 * MEGA_MUSHROOM_TAG(320); the ROM debug table names those profiles
 * KINOKO_CREATE_TAG and KINOKO_TAG. Both factories construct this class.
 * Historical aliases: MegaMushroomTag_Spawn / MegaMushroomTag_SpawnInfo
 * and daObjKinokoTag_c_Spawn / MegaMushroomCreateTag_SpawnInfo.
 * Private helper spellings are inferred; their class ownership, bodies,
 * calls, and ordering are byte/relocation proven.
 *
 * mwccarm emits ordinary text sections in reverse source order, so the
 * ROM-high factory is defined first. InitResources is the key function;
 * with the inline destructor in the real header, the compiler naturally owns
 * retail D1/D0 plus the class RTTI, type name, and vtable.
 *
 * Notes:
 * - gScaleUpKinokoModelFile is the ov002 ModelFile handle for
 *   scale_up_kinoko.bmd; ov002_handles.cpp owns it.
 * - Behavior links the nearest PILE (actor ID 0x1b) back to this tag through
 *   daObjPile_c::mLinkedTag.
 */

#include "daObjKinokoTag_c.h"
#include "SpawnInfo.h"
#include "dExtSimpleModel_c.h"
#include "SharedFilePtr.h"
#include "daObjPile_c.h"
#include "math/CalcLib.h"

/* dCc_c flags / vulnFlags / hitFlags bits, after the bit table in include/dCc_c.h. */
enum {
    CC_CHAR_MOVE = 0x2,
    CC_SPIN_POUND = 0x20,
    CC_PLAYER_INTERACT = 0x800000
};

/* Actor ids, from symbols/actor_debug_names.tsv. */
enum {
    ACTOR_SCALEUP_KINOKO = 277
};

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjKinokoTag_c_ActorId {
    ACTOR_PILE = 27,
    ACTOR_KINOKO_CREATE_TAG = 319,
    ACTOR_KINOKO_TAG = 320,
};

extern ModelFile gScaleUpKinokoModelFile;

daObjKinokoTag_c *daObjKinokoTag_c_classInit_KINOKO_TAG() {
    return new daObjKinokoTag_c();
}

/* The actor profile. */
extern "C" SpawnInfo<daObjKinokoTag_c> g_profile_KINOKO_TAG = {
    daObjKinokoTag_c_classInit_KINOKO_TAG,
    0x0140,
    0x013e,
    0x00000003,
    0x00060000,
    0x00200000,
    0x01000000,
    0};

daObjKinokoTag_c *daObjKinokoTag_c_classInit_KINOKO_CREATE_TAG() {
    return new daObjKinokoTag_c();
}

/* The actor profile. */
extern "C" SpawnInfo<daObjKinokoTag_c> g_profile_KINOKO_CREATE_TAG = {
    daObjKinokoTag_c_classInit_KINOKO_CREATE_TAG, 0x013f, 0x013d, 0, 0, 0, 0, 0};

s32 daObjKinokoTag_c::InitResources() {
    mMovingCylinderClsn.Init(this, 0x12c000, 0x32000, CC_CHAR_MOVE | CC_PLAYER_INTERACT, CC_SPIN_POUND);
    mGroupId = param1;
    dExtSimpleModel_c::LoadFile(gScaleUpKinokoModelFile);
    return 1;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

s32 daObjKinokoTag_c::Behavior() {
    dActor_c *other;
    if (IsActorID(this, ACTOR_KINOKO_TAG)) {
        if (!mSearchedForPile) {
            other = FindWithActorID(ACTOR_PILE, 0);
            while (other != 0) {
                if (Vec3_Dist(&mPos, &other->mPos) < 0x96000) {
                    mHasLinkedPile = 1;
                    ((daObjPile_c *)other)->mLinkedTag = this;
                    mSearchedForPile = 1;
                    return 1;
                }
                other = FindWithActorID(ACTOR_PILE, other);
            }
            mSearchedForPile = 1;
        }
    }

    if (!mHasMatchingTag) {
        daObjKinokoTag_c *tag = (daObjKinokoTag_c *)FindWithActorID(ACTOR_KINOKO_CREATE_TAG, 0);
        while (tag != 0) {
            if (mGroupId == tag->mGroupId)
                mHasMatchingTag = 1;
            tag = (daObjKinokoTag_c *)FindWithActorID(ACTOR_KINOKO_CREATE_TAG, tag);
        }
        if (!mHasMatchingTag)
            MarkForDestruction();
    }

    if (IsActorID(this, ACTOR_KINOKO_TAG)) {
        if (mHasLinkedPile == 1) {
            if (mLinkedPileGone)
                SpawnMegaMushroom();
        } else {
            TrySpawnMegaMushroom();
        }
    }

    mMovingCylinderClsn.Clear();
    mMovingCylinderClsn.Update();
    return 1;
}

s32 daObjKinokoTag_c::CleanupResources() {
    gScaleUpKinokoModelFile.Release();
    return 1;
}

void daObjKinokoTag_c::TrySpawnMegaMushroom() {
    if (mMovingCylinderClsn.otherOwner == 0)
        return;
    if ((mMovingCylinderClsn.hitFlags & CC_SPIN_POUND) == 0)
        return;
    SpawnMegaMushroom();
}

void daObjKinokoTag_c::SpawnMegaMushroom() {
    daObjKinokoTag_c *tag = (daObjKinokoTag_c *)FindWithActorID(ACTOR_KINOKO_CREATE_TAG, 0);
    while (tag != 0) {
        if (mGroupId == tag->mGroupId) {
            Vector3 *tagPos = &tag->mPos;
            Vector3 spawnPos;
            spawnPos.x = tagPos->x;
            spawnPos.y = tagPos->y;
            spawnPos.z = tagPos->z;

            LandingDustAt(spawnPos, true);
            dActor_c *mushroom = Spawn(ACTOR_SCALEUP_KINOKO, 0xd, tag->mPos, 0, mAreaId, -1);
            mushroom->mSpeed.y = 0x28000;

            tag->KillAndTrackInDeathTable();
            KillAndTrackInDeathTable();
            return;
        }

        tag = (daObjKinokoTag_c *)FindWithActorID(ACTOR_KINOKO_CREATE_TAG, tag);
    }
}
