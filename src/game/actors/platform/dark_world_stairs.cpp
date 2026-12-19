enum d_a_obj_km1_dorifu_AssetId {
    ASSET_KM1_DORIFU0_BMD = 0x0649,
    ASSET_KM1_DORIFU0_KCL = 0x064a,
    ASSET_KM1_DORIFU1_BMD = 0x064b,
    ASSET_KM1_DORIFU1_KCL = 0x064c,
    ASSET_KM1_DORIFU2_BMD = 0x064d,
    ASSET_KM1_DORIFU2_KCL = 0x064e,
    ASSET_KM1_DORIFU3_BMD = 0x064f,
    ASSET_KM1_DORIFU3_KCL = 0x0650,
    ASSET_KM1_DORIFU4_BMD = 0x0651,
    ASSET_KM1_DORIFU4_KCL = 0x0652
};

#include "game/actors/platform/dark_world_stairs.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/surface_params.h"

extern ModelFile gKm1Dorifu0ModelFile;
extern ClsnFile gKm1Dorifu0CollisionFile;
extern CLPS_Block sKm1Dorifu0Clps;
extern ModelFile gKm1Dorifu1ModelFile;
extern ClsnFile gKm1Dorifu1CollisionFile;
extern CLPS_Block sKm1Dorifu1Clps;
extern ModelFile gKm1Dorifu2ModelFile;
extern ClsnFile gKm1Dorifu2CollisionFile;
extern CLPS_Block sKm1Dorifu2Clps;
extern ModelFile gKm1Dorifu3ModelFile;
extern ClsnFile gKm1Dorifu3CollisionFile;
extern CLPS_Block sKm1Dorifu3Clps;
extern ModelFile gKm1Dorifu4ModelFile;
extern ClsnFile gKm1Dorifu4CollisionFile;
extern CLPS_Block sKm1Dorifu4Clps;

daObjKm1_Dorifu_c *daObjKm1_Dorifu_c_classInit() {
    return new daObjKm1_Dorifu_c();
}

extern "C" SpawnInfo<daObjKm1_Dorifu_c> g_profile_KM1_DORIFU = {
    daObjKm1_Dorifu_c_classInit,
    0x0086,
    0x00af,
    0,
    0x00500000,
    0x01000000,
    0x02000000,
    0};

daObjDorifuResources sKm1DorifuResources[5] = {
    {&gKm1Dorifu0ModelFile, &gKm1Dorifu0CollisionFile, &sKm1Dorifu0Clps},
    {&gKm1Dorifu1ModelFile, &gKm1Dorifu1CollisionFile, &sKm1Dorifu1Clps},
    {&gKm1Dorifu2ModelFile, &gKm1Dorifu2CollisionFile, &sKm1Dorifu2Clps},
    {&gKm1Dorifu3ModelFile, &gKm1Dorifu3CollisionFile, &sKm1Dorifu3Clps},
    {&gKm1Dorifu4ModelFile, &gKm1Dorifu4CollisionFile, &sKm1Dorifu4Clps}};

s32 daObjKm1_Dorifu_c::InitResources() {
    return daObjDorifu_c::InitResources(sKm1DorifuResources);
}

s32 daObjKm1_Dorifu_c::CleanupResources() {
    return daObjDorifu_c::CleanupResources(sKm1DorifuResources);
}

ModelFile gKm1Dorifu0ModelFile(ASSET_KM1_DORIFU0_BMD);
ModelFile gKm1Dorifu1ModelFile(ASSET_KM1_DORIFU1_BMD);
ModelFile gKm1Dorifu2ModelFile(ASSET_KM1_DORIFU2_BMD);
ModelFile gKm1Dorifu3ModelFile(ASSET_KM1_DORIFU3_BMD);
ModelFile gKm1Dorifu4ModelFile(ASSET_KM1_DORIFU4_BMD);
ClsnFile gKm1Dorifu0CollisionFile(ASSET_KM1_DORIFU0_KCL);
ClsnFile gKm1Dorifu1CollisionFile(ASSET_KM1_DORIFU1_KCL);
ClsnFile gKm1Dorifu2CollisionFile(ASSET_KM1_DORIFU2_KCL);
ClsnFile gKm1Dorifu3CollisionFile(ASSET_KM1_DORIFU3_KCL);
ClsnFile gKm1Dorifu4CollisionFile(ASSET_KM1_DORIFU4_KCL);
