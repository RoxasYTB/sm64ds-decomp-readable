enum d_a_obj_km3_dorifu_AssetId {
    ASSET_KM3_DAN0_BMD = 0x066f,
    ASSET_KM3_DAN0_KCL = 0x0670,
    ASSET_KM3_DAN1_BMD = 0x0671,
    ASSET_KM3_DAN1_KCL = 0x0672,
    ASSET_KM3_DAN2_BMD = 0x0673,
    ASSET_KM3_DAN2_KCL = 0x0674,
    ASSET_KM3_DAN3_BMD = 0x0675,
    ASSET_KM3_DAN3_KCL = 0x0676,
    ASSET_KM3_DAN4_BMD = 0x0677,
    ASSET_KM3_DAN4_KCL = 0x0678
};

#include "game/actors/platform/sky_stairs.h"
#include "engine/file/shared_file_ref.h"

extern CLPS_Block sObjKm3DorifuClps1;
extern CLPS_Block sObjKm3DorifuClps2;
extern CLPS_Block sObjKm3DorifuClps0;

extern SharedFilePtr *sKm3DorifuResources[10];

daObjKm3_Dorifu_c *daObjKm3_Dorifu_c_classInit() {
    return new daObjKm3_Dorifu_c();
}

s32 daObjKm3_Dorifu_c::InitResources() {
    return daObjDorifu_c::InitResources((daObjDorifuResources *)sKm3DorifuResources);
}

s32 daObjKm3_Dorifu_c::CleanupResources() {
    return daObjDorifu_c::CleanupResources((daObjDorifuResources *)sKm3DorifuResources);
}

ModelFile gKm3Dan0ModelFile(ASSET_KM3_DAN0_BMD);
ModelFile gKm3Dan1ModelFile(ASSET_KM3_DAN1_BMD);
ModelFile gKm3Dan2ModelFile(ASSET_KM3_DAN2_BMD);
ModelFile gKm3Dan3ModelFile(ASSET_KM3_DAN3_BMD);
ModelFile gKm3Dan4ModelFile(ASSET_KM3_DAN4_BMD);
ClsnFile gKm3Dan0CollisionFile(ASSET_KM3_DAN0_KCL);
ClsnFile gKm3Dan1CollisionFile(ASSET_KM3_DAN1_KCL);
ClsnFile gKm3Dan2CollisionFile(ASSET_KM3_DAN2_KCL);
ClsnFile gKm3Dan3CollisionFile(ASSET_KM3_DAN3_KCL);
ClsnFile gKm3Dan4CollisionFile(ASSET_KM3_DAN4_KCL);

SharedFilePtr *sKm3DorifuResources[10] = {
    &gKm3Dan0ModelFile, &gKm3Dan0CollisionFile, (SharedFilePtr *)&sObjKm3DorifuClps0,
    &gKm3Dan1ModelFile, &gKm3Dan1CollisionFile, (SharedFilePtr *)&sObjKm3DorifuClps1,
    &gKm3Dan2ModelFile, &gKm3Dan2CollisionFile, (SharedFilePtr *)&sObjKm3DorifuClps2,
    &gKm3Dan3ModelFile,
};
