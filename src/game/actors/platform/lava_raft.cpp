enum daObjFl_Block_c_AssetId { ASSET_FL_BLOCK_BMD = 0x05f1, ASSET_FL_BLOCK_KCL = 0x05f2 };

#include "game/actor/spawn_params.h"
#include "game/actors/platform/lava_raft.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"

#define OBJ_FL_BLOCK_CLSN_SCALE 0x199

enum daObjFl_Block_c_ActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFile gFlBlockModelFile;
extern ClsnFile gFlBlockCollisionFile;
extern CLPS_Block sFlBlockClpsBlock;

extern "C" {
}

daObjFl_Block_c *daObjFl_Block_c_classInit(void) {
    return new daObjFl_Block_c;
}

#pragma push
#pragma long_calls on
void daObjFl_Block_c::StoodOnCallback(dBgW *collider, dActor_c *self, dActor_c *other) {
    static_cast<daObjFl_Block_c *>(self)->OnStoodOn(other);
}
#pragma pop

void daObjFl_Block_c::OnStoodOn(dActor_c *other) {
    u8 isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        mHadClsn = 1;
}

s32 daObjFl_Block_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gFlBlockModelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(gFlBlockCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, OBJ_FL_BLOCK_CLSN_SCALE, mAngle.y, sFlBlockClpsBlock);

    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);
    mMeshCollider.SetStoodOnCallback(&StoodOnCallback);

    mMaxPosY = mPos.y;
    return 1;
}

s32 daObjFl_Block_c::Behavior() {
    mMeshCollider.SetClipRadius(FX32_CONST(336));

    if (mHadClsn) {
        mPos.y -= FX32_CONST(2);
        if (mPos.y < mMaxPosY - FX32_CONST(200))
            mPos.y = mMaxPosY - FX32_CONST(200);
        mHadClsn = 0;
    } else {
        mPos.y += FX32_CONST(2);
        if (mPos.y > mMaxPosY)
            mPos.y = mMaxPosY;
    }

    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0) != 0)
        UpdateClsnPosAndRot();
    return 1;
}

s32 daObjFl_Block_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjFl_Block_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    gFlBlockModelFile.Release();
    gFlBlockCollisionFile.Release();
    return 1;
}

ModelFile gFlBlockModelFile(ASSET_FL_BLOCK_BMD);
ClsnFile gFlBlockCollisionFile(ASSET_FL_BLOCK_KCL);

extern "C" SpawnInfo<daObjFl_Block_c> g_profile_FL_BLOCK = {
    daObjFl_Block_c_classInit, 74, 282, 0x00000002, 0x00080000, 0x00150000, 0x02000000, 0x02000000};
