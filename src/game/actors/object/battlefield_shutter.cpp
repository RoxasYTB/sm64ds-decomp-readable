enum d_a_obj_b_swdoor_AssetId {
    ASSET_B_ANA_SHUTTER_BMD = 0x05a3,
    ASSET_B_ANA_SHUTTER_KCL = 0x05a4
};

#include "game/actors/object/battlefield_shutter.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern ResourceDescriptor sSwitchDoorResources;

daObjBSwdoor_c *daObjBSwdoor_c_classInit() {
    return new daObjBSwdoor_c();
}

s32 daObjBSwdoor_c::InitResources() {
    s32 r = InitResourcesFrom(&sSwitchDoorResources);
    mMeshCollider.Enable(this);
    return r;
}

s32 daObjBSwdoor_c::Behavior() {
    s32 r = UpdateShutter();
    UpdateClsnPosAndRot();
    return r;
}

#pragma long_calls on
s32 daObjBSwdoor_c::CleanupResources() {
    return CleanupResourcesFrom(&sSwitchDoorResources);
}
#pragma long_calls off

ModelFile gBAnaShutterModelFile(ASSET_B_ANA_SHUTTER_BMD);
ClsnFile gBAnaShutterCollisionFile(ASSET_B_ANA_SHUTTER_KCL);
