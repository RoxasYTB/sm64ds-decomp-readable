enum d_a_obj_emm_log_AssetId { ASSET_EMM_LOG_BMD = 0x05e3, ASSET_EMM_LOG_KCL = 0x05e4 };

#include "game/actors/platform/big_moving_log.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"

#define OBJ_EMM_LOG_AMPLITUDE_PARAM_MASK 0xff
#define OBJ_EMM_LOG_AMPLITUDE_UNSET 0xff
#define OBJ_EMM_LOG_BOB_PHASE_STEP DEG(2.8125)

struct daObjEmmLog_c_Resources {
    SharedFilePtr *model;
    SharedFilePtr *collision;
    CLPS_Block *clps;
};

extern daObjEmmLog_c_Resources sEmmLogResources;

daObjEmmLog_c *daObjEmmLog_c_classInit() {
    return new daObjEmmLog_c();
}

s32 daObjEmmLog_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*sEmmLogResources.model), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*sEmmLogResources.collision), mClsnMat, FX32_ONE,
                          mAngle.y, *sEmmLogResources.clps);

    mBasePosY = mPos.y;
    u8 amplitude = param1 & OBJ_EMM_LOG_AMPLITUDE_PARAM_MASK;
    if (amplitude == OBJ_EMM_LOG_AMPLITUDE_UNSET || param1 == 0)
        mBobAmplitude = FX32_CONST(100);
    else
        mBobAmplitude = amplitude * FX32_CONST(10);

    mBobPhase = mAngle.x;
    return 1;
}

s32 daObjEmmLog_c::Behavior() {
    mMeshCollider.SetClipRadius(FX32_CONST(1536));

    int s = FX_SinIdx((u16)mBobPhase >> 4);
    int m = FX_MUL(mBobAmplitude, s);
    mPos.y = mBasePosY + m;

    mBobPhase += OBJ_EMM_LOG_BOB_PHASE_STEP;

    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    IsClsnInRange(FX32_CONST(1536), 0);
    return 1;
}

s32 daObjEmmLog_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjEmmLog_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sEmmLogResources.model->Release();
    sEmmLogResources.collision->Release();
    return 1;
}

ModelFile gEmmLogModelFile(ASSET_EMM_LOG_BMD);
ClsnFile gEmmLogCollisionFile(ASSET_EMM_LOG_KCL);

extern CLPS_Block sEmmLogClpsBlock;

daObjEmmLog_c_Resources sEmmLogResources = {
    &gEmmLogModelFile,
    &gEmmLogCollisionFile,
    &sEmmLogClpsBlock,
};
