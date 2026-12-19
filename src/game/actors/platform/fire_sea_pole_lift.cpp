enum d_a_obj_km2_ami_bou_AssetId { ASSET_KM2_AMI_BOU_BMD = 0x065d, ASSET_KM2_AMI_BOU_KCL = 0x065e };

#include "game/actors/platform/fire_sea_pole_lift.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"

enum {
    kUnsetParam = 0xffff,
    kLoweredY = 0x12c000,
    kRiseAmp = 0x7000,
    kFallAmp = 0x3000,
    kPhaseStep = 0x100,
    kMeshScale = 0x199,
    kCylinderRadius = 0x35555,
    kCylinderHeight = 0x258000,
    kClsnFlags = 0x0280000c,
    kOnScreenRange = 0x400000
};

extern ClsnFile gKm2AmiBouCollisionFile;
extern ModelFile gKm2AmiBouModelFile;
extern CLPS_Block sObjKm2AmiBouClps;

daObjKm2_Ami_Bou_c *daObjKm2_Ami_Bou_c_classInit() {
    return new daObjKm2_Ami_Bou_c();
}

extern "C" SpawnInfo<daObjKm2_Ami_Bou_c> g_profile_KM2_AMI_BOU = {
    daObjKm2_Ami_Bou_c_classInit,
    0x008e,
    0x00d5,
    2,
    0x00100000,
    0x00300000,
    0x01000000,
    0};

s32 daObjKm2_Ami_Bou_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gKm2AmiBouModelFile), 1, -1);
    if (param1 != kUnsetParam)
        mPos.y -= kLoweredY;
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(gKm2AmiBouCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, kMeshScale, mAngle.y, sObjKm2AmiBouClps);
    mdCcAc_c.Init(this, kCylinderRadius, kCylinderHeight, kClsnFlags, 0);
    return 1;
}

s32 daObjKm2_Ami_Bou_c::Behavior() {
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    if (param1 != kUnsetParam)
        mPos.y += FX_MUL(FX_SinIdx((u16)mHeightAng >> 4), kRiseAmp);
    else
        mPos.y -= FX_MUL(FX_SinIdx((u16)mHeightAng >> 4), kFallAmp);
    mHeightAng += kPhaseStep;
    UpdateModelPosAndRotY();
    if (IsClsnInRangeOnScreen(kOnScreenRange, 0))
        UpdateClsnPosAndRot();
    return 1;
}

s32 daObjKm2_Ami_Bou_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjKm2_Ami_Bou_c::CleanupResources() {
    mMeshCollider.Disable();
    gKm2AmiBouModelFile.Release();
    gKm2AmiBouCollisionFile.Release();
    return 1;
}

ModelFile gKm2AmiBouModelFile(ASSET_KM2_AMI_BOU_BMD);
ClsnFile gKm2AmiBouCollisionFile(ASSET_KM2_AMI_BOU_KCL);
