enum DAObjKm3KaitendaiAssetId {
    ASSET_KM3_KAITENDAI_BMD = 0x067d,
    ASSET_KM3_KAITENDAI_KCL = 0x067e
};

#include "engine/file/shared_file_ref.h"
#include "engine/collision/surface_params.h"

#include "engine/file/resource_spec.h"

extern ModelFile g_km3_kaitendai_model_file;
extern ClsnFile g_km3_kaitendai_collision_file;

extern CLPSBlock g_km3_kaitendai_clps;

ResourceDescriptor s_km3_kaitendai_resources = {&g_km3_kaitendai_model_file, &g_km3_kaitendai_collision_file,
                                          &g_km3_kaitendai_clps};

#include "game/actors/platform/sky_rotating_platform.h"
#include "game/actor/spawn_params.h"

#define OBJ_KM3_KAITENDAI_VARIANT_MASK 0xff
s16 g_km3_kaitendai_rotation_increment = 312;
s16 g_km3_kaitendai_alternate_rotation_increment = 624;

daObjKm3_Kaitendai_c *da_obj_km3_kaitendai_c_class_init() {
    return new daObjKm3_Kaitendai_c();
}

extern "C" SpawnInfo<daObjKm3_Kaitendai_c> g_profile_km3_kaitendai = {
    da_obj_km3_kaitendai_c_class_init,
    0x009c,
    0x00e3,
    2,
    0,
    0x00380000,
    0x02000000,
    0};

s32 daObjKm3_Kaitendai_c::init_resources() {
    s16 rotation_increment = g_km3_kaitendai_rotation_increment;
    if ((param1 & OBJ_KM3_KAITENDAI_VARIANT_MASK) == 1)
        rotation_increment = g_km3_kaitendai_alternate_rotation_increment;
    return init_resources_from(&s_km3_kaitendai_resources, rotation_increment);
}

s32 daObjKm3_Kaitendai_c::cleanup_resources() {
    return cleanup_resources_from(&s_km3_kaitendai_resources);
}

ModelFile g_km3_kaitendai_model_file(ASSET_KM3_KAITENDAI_BMD);
ClsnFile g_km3_kaitendai_collision_file(ASSET_KM3_KAITENDAI_KCL);
