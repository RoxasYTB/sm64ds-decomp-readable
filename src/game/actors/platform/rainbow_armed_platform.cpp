enum d_a_obj_rc_guruguru_AssetId { ASSET_RC_GURUGURU_BMD = 0x06a4, ASSET_RC_GURUGURU_KCL = 0x06a5 };

#include "game/actor/spawn_params.h"
#include "game/actors/platform/rainbow_armed_platform.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/surface_params.h"

#define MFLAG_OFF_SCREEN 0x8

#define OBJ_RC_GURUGURU_DEFAULT_SPIN -0x80

struct RcGuruguruAssets {
    SharedFilePtr *modelFile;
    SharedFilePtr *clsnFile;
    CLPS_Block *clps;
};
extern RcGuruguruAssets sRcGuruguruAssets;

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

daObjRc_Guruguru_c *daObjRc_Guruguru_c_classInit() {
    return new daObjRc_Guruguru_c();
}

s32 daObjRc_Guruguru_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*sRcGuruguruAssets.modelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(*sRcGuruguruAssets.clsnFile);
    mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, *sRcGuruguruAssets.clps);

    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);

    mAngVelY = OBJ_RC_GURUGURU_DEFAULT_SPIN;
    if (mAngle.z != 0)
        mAngVelY = mAngle.z;
    return 1;
}

s32 daObjRc_Guruguru_c::Behavior() {
    mAngle.y += mAngVelY;

    if (IsOffScreen(this)) {
        if (mMeshCollider.IsEnabled())
            mMeshCollider.Disable();
        return 1;
    }

    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();
    return 1;
}

s32 daObjRc_Guruguru_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjRc_Guruguru_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    sRcGuruguruAssets.modelFile->Release();
    sRcGuruguruAssets.clsnFile->Release();
    return 1;
}

ModelFile gRcGuruguruModelFile(ASSET_RC_GURUGURU_BMD);
ClsnFile gRcGuruguruCollisionFile(ASSET_RC_GURUGURU_KCL);

extern CLPS_Block sObjRcGuruguruClps;

RcGuruguruAssets sRcGuruguruAssets = {
    &gRcGuruguruModelFile,
    &gRcGuruguruCollisionFile,
    &sObjRcGuruguruClps,
};

extern "C" SpawnInfo<daObjRc_Guruguru_c> g_profile_RC_GURUGURU = {daObjRc_Guruguru_c_classInit,
                                                                  132,
                                                                  262,
                                                                  0x00000002,
                                                                  0x00000000,
                                                                  0x00800000,
                                                                  0x02000000,
                                                                  0x00000000};
