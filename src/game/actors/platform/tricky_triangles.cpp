enum d_a_obj_rc_dorifu_AssetId {
    ASSET_RC_DORIFU0_BMD = 0x069a,
    ASSET_RC_DORIFU0_KCL = 0x069b,
    ASSET_RC_DORIFU1_BMD = 0x069c,
    ASSET_RC_DORIFU1_KCL = 0x069d,
    ASSET_RC_DORIFU2_BMD = 0x069e,
    ASSET_RC_DORIFU2_KCL = 0x069f,
    ASSET_RC_DORIFU3_BMD = 0x06a0,
    ASSET_RC_DORIFU3_KCL = 0x06a1,
    ASSET_RC_DORIFU4_BMD = 0x06a2,
    ASSET_RC_DORIFU4_KCL = 0x06a3
};

#include "game/actors/platform/tricky_triangles.h"
#include "game/actor/spawn_params.h"

extern CLPS_Block sObjRcDorifuClps2;

extern CLPS_Block sObjRcDorifuClps3;

extern CLPS_Block sObjRcDorifuClps1;

extern CLPS_Block sObjRcDorifuClps0;

extern CLPS_Block sObjRcDorifuClps4;

extern ModelFile gRcDorifu0ModelFile;
extern ClsnFile gRcDorifu0CollisionFile;
extern ModelFile gRcDorifu1ModelFile;
extern ClsnFile gRcDorifu1CollisionFile;
extern ModelFile gRcDorifu2ModelFile;
extern ClsnFile gRcDorifu2CollisionFile;
extern ModelFile gRcDorifu3ModelFile;
extern ClsnFile gRcDorifu3CollisionFile;
extern ModelFile gRcDorifu4ModelFile;
extern ClsnFile gRcDorifu4CollisionFile;

daObjRc_Dorifu_c *daObjRc_Dorifu_c_classInit() {
    return new daObjRc_Dorifu_c();
}

extern "C" SpawnInfo<daObjRc_Dorifu_c> g_profile_RC_DORIFU = {
    daObjRc_Dorifu_c_classInit,
    0x007b,
    0x00fd,
    0,
    0x00500000,
    0x01000000,
    0x02000000,
    0};

daObjDorifuResources sRcDorifuResources[5] = {
    {&gRcDorifu0ModelFile, &gRcDorifu0CollisionFile, &sObjRcDorifuClps0},
    {&gRcDorifu1ModelFile, &gRcDorifu1CollisionFile, &sObjRcDorifuClps1},
    {&gRcDorifu2ModelFile, &gRcDorifu2CollisionFile, &sObjRcDorifuClps2},
    {&gRcDorifu3ModelFile, &gRcDorifu3CollisionFile, &sObjRcDorifuClps3},
    {&gRcDorifu4ModelFile, &gRcDorifu4CollisionFile, &sObjRcDorifuClps4}};

s32 daObjRc_Dorifu_c::InitResources() {
    return daObjDorifu_c::InitResources(sRcDorifuResources);
}

s32 daObjRc_Dorifu_c::CleanupResources() {
    return daObjDorifu_c::CleanupResources(sRcDorifuResources);
}

ModelFile gRcDorifu0ModelFile(ASSET_RC_DORIFU0_BMD);
ModelFile gRcDorifu1ModelFile(ASSET_RC_DORIFU1_BMD);
ModelFile gRcDorifu2ModelFile(ASSET_RC_DORIFU2_BMD);
ModelFile gRcDorifu3ModelFile(ASSET_RC_DORIFU3_BMD);
ModelFile gRcDorifu4ModelFile(ASSET_RC_DORIFU4_BMD);
ClsnFile gRcDorifu0CollisionFile(ASSET_RC_DORIFU0_KCL);
ClsnFile gRcDorifu1CollisionFile(ASSET_RC_DORIFU1_KCL);
ClsnFile gRcDorifu2CollisionFile(ASSET_RC_DORIFU2_KCL);
ClsnFile gRcDorifu3CollisionFile(ASSET_RC_DORIFU3_KCL);
ClsnFile gRcDorifu4CollisionFile(ASSET_RC_DORIFU4_KCL);
