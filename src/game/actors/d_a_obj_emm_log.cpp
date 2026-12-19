//cpp
/**
 * Tiny-Huge Island rolling log -- ov052/daObjEmmLog_c (7 functions).
 *
 * ROM run. Bobs mPos.y on a sine of mBobPhase;
 * nothing writes mAngle*.
 *
 * FUNCTION ORDER IS DELIBERATELY THE REVERSE OF THE ROM'S -- mwccarm 2004/b56
 * emits one .text section per function in the reverse of source order.
 *
 * daObjEmmLog_c_classInit is reconstructed (RTTI daObjEmmLog_c, EMM_LOG
 * registry). Retail does not store that spelling.
 *
 * What stays, and why:
 * - dBgW::SetClipRadius is an 8-byte store into dBgW+0x0c. This TU calls it;
 *   naming belongs with dBgW in arm9.
 * - sEmmLogResources is this overlay's BMD/KCL/CLPS bundle.
 * - The bob reads the arm9 sine table, FX_SinCosTable_, through FX_SinIdx.
 * - Inline destructor (out-of-line emits D0 before D1 plus a homeless D2).
 * - g_profile_EMM_LOG lives outside this TU (S14).
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_emm_log_AssetId { ASSET_EMM_LOG_BMD = 0x05e3, ASSET_EMM_LOG_KCL = 0x05e4 };

#include "daObjEmmLog_c.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define OBJ_EMM_LOG_AMPLITUDE_PARAM_MASK 0xff
#define OBJ_EMM_LOG_AMPLITUDE_UNSET 0xff /* amplitude byte read as the default 100.0 */
#define OBJ_EMM_LOG_BOB_PHASE_STEP DEG(2.8125) /* mBobPhase advance per frame */

struct daObjEmmLog_c_Resources {
    SharedFilePtr *model;
    SharedFilePtr *collision;
    CLPS_Block *clps;
};

extern daObjEmmLog_c_Resources sEmmLogResources; /* defined with the file handles */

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

/* Both destructors are emitted from the INLINE `~daObjEmmLog_c() {}` in
 * include/daObjEmmLog_c.h -- there is deliberately no body here. */

/* The log's model and collision file handles; sEmmLogResources.model
 * and .collision point at them. */
ModelFile gEmmLogModelFile(ASSET_EMM_LOG_BMD);
ClsnFile gEmmLogCollisionFile(ASSET_EMM_LOG_KCL);

extern CLPS_Block sEmmLogClpsBlock;

daObjEmmLog_c_Resources sEmmLogResources = {
    &gEmmLogModelFile,
    &gEmmLogCollisionFile,
    &sEmmLogClpsBlock,
};
