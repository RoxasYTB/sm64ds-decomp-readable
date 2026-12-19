enum DAObjBkUkisimaAssetId { ASSET_BK_UKISIMA_BMD = 0x05a1, ASSET_BK_UKISIMA_KCL = 0x05a2 };

#include "game/actor/spawn_params.h"
#include "game/actors/platform/fortress_rotating_platform.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

s16 s_bk_ukisima_spin_step = 0x80;
extern ResourceDescriptor s_bk_ukisima_resources;
extern struct CLPSBlock s_obj_bk_ukisima_clps;

daObjBk_Ukisima_c *da_obj_bk_ukisima_c_class_init() {
    return new daObjBk_Ukisima_c();
}

s32 daObjBk_Ukisima_c::init_resources() {
    return init_resources_from(&s_bk_ukisima_resources, s_bk_ukisima_spin_step);
}

s32 daObjBk_Ukisima_c::cleanup_resources() {
    return cleanup_resources_from(&s_bk_ukisima_resources);
}

ModelFile g_bk_ukisima_model_file(ASSET_BK_UKISIMA_BMD);
ClsnFile g_bk_ukisima_collision_file(ASSET_BK_UKISIMA_KCL);

ResourceDescriptor s_bk_ukisima_resources = {
    &g_bk_ukisima_model_file,
    &g_bk_ukisima_collision_file,
    &s_obj_bk_ukisima_clps,
};

extern "C" SpawnInfo<daObjBk_Ukisima_c> g_profile_bk_ukisima = {da_obj_bk_ukisima_c_class_init,
                                                                50,
                                                                203,
                                                                0x00000002,
                                                                0x003e8000,
                                                                0x007d0000,
                                                                0x02000000,
                                                                0x00cd0000};
