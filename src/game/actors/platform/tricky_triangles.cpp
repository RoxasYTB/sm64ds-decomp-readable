enum DAObjRcDorifuAssetId {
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

extern CLPSBlock s_obj_rc_dorifu_clps2;

extern CLPSBlock s_obj_rc_dorifu_clps3;

extern CLPSBlock s_obj_rc_dorifu_clps1;

extern CLPSBlock s_obj_rc_dorifu_clps0;

extern CLPSBlock s_obj_rc_dorifu_clps4;

extern ModelFileRef g_rc_dorifu0_model_file;
extern CollisionFileRef g_rc_dorifu0_collision_file;
extern ModelFileRef g_rc_dorifu1_model_file;
extern CollisionFileRef g_rc_dorifu1_collision_file;
extern ModelFileRef g_rc_dorifu2_model_file;
extern CollisionFileRef g_rc_dorifu2_collision_file;
extern ModelFileRef g_rc_dorifu3_model_file;
extern CollisionFileRef g_rc_dorifu3_collision_file;
extern ModelFileRef g_rc_dorifu4_model_file;
extern CollisionFileRef g_rc_dorifu4_collision_file;

daObjRc_Dorifu_c* da_obj_rc_dorifu_c_class_init()
{
    return new daObjRc_Dorifu_c();
}

extern "C" SpawnInfo<daObjRc_Dorifu_c> g_profile_rc_dorifu
        = { da_obj_rc_dorifu_c_class_init, 0x007b, 0x00fd, 0, 0x00500000, 0x01000000, 0x02000000, 0 };

DaObjDorifuResources s_rc_dorifu_resources[5]
        = { { &g_rc_dorifu0_model_file, &g_rc_dorifu0_collision_file, &s_obj_rc_dorifu_clps0 },
            { &g_rc_dorifu1_model_file, &g_rc_dorifu1_collision_file, &s_obj_rc_dorifu_clps1 },
            { &g_rc_dorifu2_model_file, &g_rc_dorifu2_collision_file, &s_obj_rc_dorifu_clps2 },
            { &g_rc_dorifu3_model_file, &g_rc_dorifu3_collision_file, &s_obj_rc_dorifu_clps3 },
            { &g_rc_dorifu4_model_file, &g_rc_dorifu4_collision_file, &s_obj_rc_dorifu_clps4 } };

s32 daObjRc_Dorifu_c::init_resources()
{
    return daObjDorifu_c::init_resources(s_rc_dorifu_resources);
}

s32 daObjRc_Dorifu_c::cleanup_resources()
{
    return daObjDorifu_c::cleanup_resources(s_rc_dorifu_resources);
}

ModelFileRef g_rc_dorifu0_model_file(ASSET_RC_DORIFU0_BMD);
ModelFileRef g_rc_dorifu1_model_file(ASSET_RC_DORIFU1_BMD);
ModelFileRef g_rc_dorifu2_model_file(ASSET_RC_DORIFU2_BMD);
ModelFileRef g_rc_dorifu3_model_file(ASSET_RC_DORIFU3_BMD);
ModelFileRef g_rc_dorifu4_model_file(ASSET_RC_DORIFU4_BMD);
CollisionFileRef g_rc_dorifu0_collision_file(ASSET_RC_DORIFU0_KCL);
CollisionFileRef g_rc_dorifu1_collision_file(ASSET_RC_DORIFU1_KCL);
CollisionFileRef g_rc_dorifu2_collision_file(ASSET_RC_DORIFU2_KCL);
CollisionFileRef g_rc_dorifu3_collision_file(ASSET_RC_DORIFU3_KCL);
CollisionFileRef g_rc_dorifu4_collision_file(ASSET_RC_DORIFU4_KCL);
