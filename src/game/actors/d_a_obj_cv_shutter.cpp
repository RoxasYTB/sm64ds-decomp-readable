enum d_a_obj_cv_shutter_AssetId { ASSET_CV_SHUTTER_BMD = 0x05d9, ASSET_CV_SHUTTER_KCL = 0x05da };

#include "daObjCvShutter_c.h"
#include "SharedFilePtr.h"

#include "ResourceDescriptor.h"

extern ResourceDescriptor sCvShutterResources;

daObjCvShutter_c *daObjCvShutter_c_classInit() {
    return new daObjCvShutter_c();
}

s32 daObjCvShutter_c::InitResources() {
    return InitResourcesFrom(&sCvShutterResources);
}

s32 daObjCvShutter_c::Behavior() {
    s32 r = UpdateShutter();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();
    return r;
}

s32 daObjCvShutter_c::CleanupResources() {
    return CleanupResourcesFrom(&sCvShutterResources);
}

ModelFile gCvShutterModelFile(ASSET_CV_SHUTTER_BMD);
ClsnFile gCvShutterCollisionFile(ASSET_CV_SHUTTER_KCL);

extern struct CLPS_Block sObjCvShutterClps;

ResourceDescriptor sCvShutterResources = {
    &gCvShutterModelFile,
    &gCvShutterCollisionFile,
    &sObjCvShutterClps,
};

extern "C" {
u32 sCvShutterBssTail[5];
}
