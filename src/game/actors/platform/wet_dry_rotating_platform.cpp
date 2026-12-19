enum DAObjWcObj07AssetId {
    ASSET_WC_OBJ07_BMD = 0x06d7,
    ASSET_WC_OBJ07_KCL = 0x06d8
};

#include "game/actor/spawn_params.h"
#include "game/actors/platform/wet_dry_rotating_platform.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern CLPSBlock s_obj_wc_obj07_clps;

extern ModelFileRef g_wc_obj07_model_file;
extern CollisionFileRef g_wc_obj07_collision_file;

ResourceSpec s_wc_obj07_resources = {
    &g_wc_obj07_model_file,
    &g_wc_obj07_collision_file,
    &s_obj_wc_obj07_clps,
};

s16 s_wc_obj07_spin_step[2] = { 0x444 };

daObjWc_Obj07_c* da_obj_wc_obj07_c_class_init()
{
    return new daObjWc_Obj07_c();
}

s32 daObjWc_Obj07_c::init_resources()
{
    return init_resources_from(&s_wc_obj07_resources, s_wc_obj07_spin_step[0]);
}

s32 daObjWc_Obj07_c::cleanup_resources()
{
    return cleanup_resources_from(&s_wc_obj07_resources);
}

ModelFileRef g_wc_obj07_model_file(ASSET_WC_OBJ07_BMD);
CollisionFileRef g_wc_obj07_collision_file(ASSET_WC_OBJ07_KCL);

extern "C" SpawnInfo<daObjWc_Obj07_c> g_profile_wc_ukisima = {
    da_obj_wc_obj07_c_class_init, 94, 270, 0x00000002, 0x00000000, 0x00110000, 0x01c20000, 0x00640000
};
