#include "game/actors/platform/lava_plank.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "nitro/fx/fx_trigonometry.h"

struct KCL_File;
struct CLPS_Block;

enum daObjFl_UkiKi_c_AssetId { ASSET_FL_UKI_KI_BMD = 0x0612, ASSET_FL_UKI_KI_KCL = 0x0613 };

ModelFile FloatingFloorLllBig_ModelFile(ASSET_FL_UKI_KI_BMD);
ClsnFile FloatingFloorLllBig_ClsnFile(ASSET_FL_UKI_KI_KCL);

extern CLPS_Block sFlUkiKiClpsBlock;

daObjFl_UkiKi_c *daObjFl_UkiKi_c_classInit() {
    return new daObjFl_UkiKi_c();
}

s32 daObjFl_UkiKi_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(FloatingFloorLllBig_ModelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(FloatingFloorLllBig_ClsnFile);
    mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sFlUkiKiClpsBlock);

    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);

    mOriginalPosY = mPos.y;
    mPhaseAngle = mAngle.x;
    return 1;
}

s32 daObjFl_UkiKi_c::Behavior() {
    mPos.y = FX_SinIdx((u16)mPhaseAngle >> 4) * 30  + mOriginalPosY;
    mPhaseAngle += DEG(5.625);

    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();

    return 1;
}

s32 daObjFl_UkiKi_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjFl_UkiKi_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    FloatingFloorLllBig_ModelFile.Release();
    FloatingFloorLllBig_ClsnFile.Release();
    return 1;
}
