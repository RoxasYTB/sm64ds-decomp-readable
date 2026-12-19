enum daObjSlIceBlock_c_AssetId { ASSET_SL_ICE_BROCK_BMD = 0x06b1, ASSET_SL_ICE_BROCK_KCL = 0x06b2 };

#include "engine/collision/surface_params.h"
#include "game/actors/object/sliding_ice.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "game/actor/terrain_actor.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_SL_ICE_BLOCK_INIT_RESOURCES_DELAY_TIMER_FRAMES 100
#define OBJ_SL_ICE_BLOCK_SHOTS_PER_CYCLE 5
#define OBJ_SL_ICE_BLOCK_SPAWN_SMALL 1
#define OBJ_SL_ICE_BLOCK_SPAWN_BIG 2
#define OBJ_SL_ICE_BLOCK_FRAMES_PER_SHOT 20

enum daObjSlIceBlock_c_ActorId {
    ACTOR_SL_ICEBLOCK_SHOT = 93,
};

extern CLPS_Block sObjSlIceBlockClps;

extern ModelFile gSlIceBrockModelFile;
extern ClsnFile gSlIceBrockCollisionFile;

#pragma defer_codegen off

daObjSlIceBlock_c::~daObjSlIceBlock_c() {}

void daObjSlIceBlock_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    Kill();
}

int daObjSlIceBlock_c::CleanupResources() {
    unsigned char ok = (actorID == ACTOR_SL_ICEBLOCK_SHOT);
    if (ok) {
        mMeshCollider.Disable();
    }
    gSlIceBrockModelFile.Release();
    gSlIceBrockCollisionFile.Release();
    return 1;
}

int daObjSlIceBlock_c::Render() {
    int x = actorID == ACTOR_SL_ICEBLOCK_SHOT;
    if (x) {
        UpdateModelPosAndRotY();
        UpdateClsnPosAndRot();
        mModel.Render(0);
    }
    return 1;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

int daObjSlIceBlock_c::Behavior() {
    if (IsActorID(this, ACTOR_SL_ICEBLOCK_SHOT)) {
        if (DecIfAbove0_Short(&mDelayTimer) == 0) {
            ApproachLinear(mHorzSpeed, 0, FX32_CONST(3));
            if (ApproachLinear(mPos.y, mMinPosY, FX32_CONST(10)) != 0) {
                MarkForDestruction();
            }
        }
        UpdatePos(0);
        mSoundID = Sound::PlayLong(mSoundID, NCS_SEQARC_SCENE, NCS_SE_SCL_TRIANGLE_SLIDE, mCamSpacePos, 0);
    } else {
        if (DecIfAbove0_Short(&mDelayTimer) == 0) {
            Vector3 pos;
            pos.x = mPos.x;
            pos.y = mPos.y;
            pos.z = mPos.z;
            int spawnType = OBJ_SL_ICE_BLOCK_SPAWN_SMALL;
            if (DecIfAbove0_Byte(&mNumToBigIce) == 0) {
                mNumToBigIce = OBJ_SL_ICE_BLOCK_SHOTS_PER_CYCLE;
                spawnType = OBJ_SL_ICE_BLOCK_SPAWN_BIG;
            } else {
                pos.y -= FX32_CONST(80);
            }
            unsigned char cnt = mNumToBigIce;
            mDelayTimer = (cnt + 1) * OBJ_SL_ICE_BLOCK_FRAMES_PER_SHOT;
            dActor_c::Spawn(ACTOR_SL_ICEBLOCK_SHOT, spawnType, pos, &mAngle, mAreaId, -1);
        }
    }
    return 1;
}

int daObjSlIceBlock_c::InitResources() {
    dExtSimpleModel_c::LoadFile(gSlIceBrockModelFile);
    dBgW_Kc::LoadFile(gSlIceBrockCollisionFile);

    if (IsActorID(this, ACTOR_SL_ICEBLOCK_SHOT)) {
        if (mModel.SetFile((BMD_File *)gSlIceBrockModelFile.filePtr, 1, -1) == 0)
            return 0;
        UpdateModelPosAndRotY();
        UpdateClsnPosAndRot();
        mMeshCollider.SetFile((KCL_File *)gSlIceBrockCollisionFile.filePtr, mClsnMat, FX32_CONST(1.0), mAngle.y,
                              sObjSlIceBlockClps);
        mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);
        mMeshCollider.edgeContacts = false;
        mMeshCollider.Enable(this);
        mHorzSpeed = FX32_CONST(45);
        mDelayTimer = OBJ_SL_ICE_BLOCK_INIT_RESOURCES_DELAY_TIMER_FRAMES;
        mPrevAngle.y = -DEG(90);
        mMinPosY = mPos.y - FX32_CONST(200);
    } else {
        mDelayTimer = mNumToBigIce * OBJ_SL_ICE_BLOCK_FRAMES_PER_SHOT;
        mNumToBigIce = OBJ_SL_ICE_BLOCK_SHOTS_PER_CYCLE;
    }
    return 1;
}

daObjSlIceBlock_c *daObjSlIceBlock_c_classInit_SL_ICEBLOCK_SHOT() {
    return new daObjSlIceBlock_c();
}

daObjSlIceBlock_c *daObjSlIceBlock_c_classInit_SL_ICEBLOCK() {
    return new daObjSlIceBlock_c();
}

ModelFile gSlIceBrockModelFile(ASSET_SL_ICE_BROCK_BMD);
ClsnFile gSlIceBrockCollisionFile(ASSET_SL_ICE_BROCK_KCL);
