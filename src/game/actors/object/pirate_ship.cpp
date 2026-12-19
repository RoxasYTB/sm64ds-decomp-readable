enum d_a_obj_ki_fune_AssetId {
    ASSET_KI_FUNE_DOWN_A_BMD = 0x0639,
    ASSET_KI_FUNE_DOWN_A_KCL = 0x063a,
    ASSET_KI_FUNE_UP_BMD = 0x063b,
    ASSET_KI_FUNE_UP_KCL = 0x063c
};

#include "game/actors/object/pirate_ship.h"
#include "game/game_decls.h"
#include "engine/math/matrix_stack.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/collision/terrain_world.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_KI_FUNE_STAR_CHECKED 1
enum d_a_obj_ki_fune_ActorId {
    ACTOR_KI_FUNE_UP = 57,
};

extern "C" {
extern unsigned char gCurrentStarId;
}
extern int IsStarCollected(int a, int b);
extern SharedFilePtr *const sKiFuneModelFiles[2];
extern SharedFilePtr *const sKiFuneCollisionFiles[2];

static inline int IsRockingHull(daObjKi_Fune_c *ship) {
    return ship->actorID == ACTOR_KI_FUNE_UP;
}

daObjKi_Fune_c *daObjKi_Fune_c_classInit_KI_FUNE() {
    return new daObjKi_Fune_c();
}

daObjKi_Fune_c *daObjKi_Fune_c_classInit_KI_FUNE_UP() {
    return new daObjKi_Fune_c();
}

int daObjKi_Fune_c::InitResources() {
    void *clpsBlocks[2];
    unsigned int idx;
    clpsBlocks[0] = sKiFuneClpsBlocks[0];
    clpsBlocks[1] = sKiFuneClpsBlocks[1];
    if (IsRockingHull(this))
        mModelIndex = 0;
    else
        mModelIndex = 1;
    idx = mModelIndex;
    SharedFilePtr *modelFile = sKiFuneModelFiles[idx];
    BMD_File *model = dExtSimpleModel_c::LoadFile(*modelFile);
    mModel.SetFile(model, 1, -1);
    UpdateModelMatrix();
    UpdateClsnPosAndRot();
    idx = mModelIndex;
    SharedFilePtr *collisionFile = sKiFuneCollisionFiles[idx];
    KCL_File *collision = dBgW_Kc::LoadFile(*collisionFile);
    CLPS_Block *clps = (CLPS_Block *)clpsBlocks[idx];
    mMeshCollider.SetFile(collision, mClsnMat, FX32_CONST(1.0), mAngle.y, *clps);
    if (mModelIndex == 0) {
        mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    }
    mMeshCollider.Enable(this);
    mSoundHandle = 0;
    mUnusedTimer = 0;
    if (gCurrentStarId > 1 && IsStarCollected(SublevelToLevel(SUBLEVEL_KAIZOKU_IRIE), OBJ_KI_FUNE_STAR_CHECKED) != 0) {
        if (mModelIndex != 0)
            return 0;
    } else if (mModelIndex == 0) {
        return 0;
    }
    return 1;
}

int daObjKi_Fune_c::Behavior() {
    if (mMeshCollider.IsEnabled() == 0) {
        mMeshCollider.Enable(this);
    }
    mMeshCollider.SetClipRadius(FX32_CONST(8192));
    if (mModelIndex == 0) {
        mBobAngle += DEG(1.198);
        mAngle.x = (s16)((FX_SinIdx((u16)mBobAngle >> 4) << 10) >> 12);
        if (DistToCPlayer() < FX32_CONST(3000)) {
            mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_BRIDGESLOPE, mCamSpacePos, 0);
        }
        UpdateModelMatrix();
        UpdateClsnPosAndRot();
    }
    return 1;
}

int daObjKi_Fune_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjKi_Fune_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sKiFuneModelFiles[mModelIndex]->Release();
    sKiFuneCollisionFiles[mModelIndex]->Release();
    return 1;
}

void daObjKi_Fune_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

ModelFile gKiFuneUpModelFile(ASSET_KI_FUNE_UP_BMD);
ModelFile gKiFuneDownAModelFile(ASSET_KI_FUNE_DOWN_A_BMD);
ClsnFile gKiFuneUpCollisionFile(ASSET_KI_FUNE_UP_KCL);
ClsnFile gKiFuneDownACollisionFile(ASSET_KI_FUNE_DOWN_A_KCL);

extern struct CLPS_Block sObjKiFuneClps1;
extern struct CLPS_Block sObjKiFuneClps0;

void *sKiFuneClpsBlocks[2] = {
    &sObjKiFuneClps0,
    &sObjKiFuneClps1,
};
extern SharedFilePtr *const sKiFuneModelFiles[2] = {
    &gKiFuneUpModelFile,
    &gKiFuneDownAModelFile,
};
extern SharedFilePtr *const sKiFuneCollisionFiles[2] = {
    &gKiFuneUpCollisionFile,
    &gKiFuneDownACollisionFile,
};
