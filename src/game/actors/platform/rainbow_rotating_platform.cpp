enum d_a_obj_rc_kaitendai_AssetId { ASSET_RC_KAITEN_BMD = 0x06a7, ASSET_RC_KAITEN_KCL = 0x06a8 };

#include "game/actors/platform/rainbow_rotating_platform.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

#define OBJ_RC_KAITENDAI_VARIANT_MASK 0xff
extern CLPS_Block sObjRcKaitendaiClps;

s16 sRcKaitendaiSpinStep[2] = {0x138};
s16 sRcKaitendaiReverseSpinStep[2] = {-0x270};

extern ResourceDescriptor sRcKaitendaiResources;

daObjRc_Kaitendai_c *daObjRc_Kaitendai_c_classInit() {
    return new daObjRc_Kaitendai_c();
}

s32 daObjRc_Kaitendai_c::InitResources() {
    s16 angle = sRcKaitendaiSpinStep[0];
    if ((param1 & OBJ_RC_KAITENDAI_VARIANT_MASK) == 1)
        angle = sRcKaitendaiReverseSpinStep[0];
    return InitResourcesFrom(&sRcKaitendaiResources, angle);
}

s32 daObjRc_Kaitendai_c::CleanupResources() {
    return CleanupResourcesFrom(&sRcKaitendaiResources);
}

ModelFile gRcKaitenModelFile(ASSET_RC_KAITEN_BMD);
ClsnFile gRcKaitenCollisionFile(ASSET_RC_KAITEN_KCL);

ResourceDescriptor sRcKaitendaiResources = {
    &gRcKaitenModelFile,
    &gRcKaitenCollisionFile,
    &sObjRcKaitendaiClps,
};
