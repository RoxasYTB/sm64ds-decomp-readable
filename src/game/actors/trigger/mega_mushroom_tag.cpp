#include "game/actors/trigger/mega_mushroom_tag.h"
#include "game/actor/spawn_params.h"
#include "engine/model/model_simple.h"
#include "engine/file/shared_file_ref.h"
#include "game/actors/object/stump.h"
#include "engine/math/calc.h"

#define ACTOR_SCALEUP_KINOKO 277
#define OBJ_KINOKO_TAG_MUSHROOM_PARAM 0xd
enum daObjKinokoTag_c_ActorId {
    ACTOR_PILE = 27,
    ACTOR_KINOKO_CREATE_TAG = 319,
    ACTOR_KINOKO_TAG = 320,
};

extern ModelFile gScaleUpKinokoModelFile;

daObjKinokoTag_c *daObjKinokoTag_c_classInit_KINOKO_TAG() {
    return new daObjKinokoTag_c();
}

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

extern "C" SpawnInfo<daObjKinokoTag_c> g_profile_KINOKO_CREATE_TAG = {
    daObjKinokoTag_c_classInit_KINOKO_CREATE_TAG, 0x013f, 0x013d, 0, 0, 0, 0, 0};

s32 daObjKinokoTag_c::InitResources() {
    mMovingCylinderClsn.Init(this, FX32_CONST(300), FX32_CONST(50), DCC_CHAR_MOVEMENT | DCC_PLAYER_INTERACT, DCC_GROUND_POUND);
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
                if (Vec3_Dist(&mPos, &other->mPos) < FX32_CONST(150)) {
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
    if ((mMovingCylinderClsn.hitFlags & DCC_GROUND_POUND) == 0)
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
            dActor_c *mushroom = Spawn(ACTOR_SCALEUP_KINOKO, OBJ_KINOKO_TAG_MUSHROOM_PARAM, tag->mPos, 0, mAreaId, -1);
            mushroom->mSpeed.y = FX32_CONST(40);

            tag->KillAndTrackInDeathTable();
            KillAndTrackInDeathTable();
            return;
        }

        tag = (daObjKinokoTag_c *)FindWithActorID(ACTOR_KINOKO_CREATE_TAG, tag);
    }
}
