enum DaObjHmMarutaCAssetId {
    ASSET_HM_MARUTA_BMD = 0x061a,
    ASSET_HM_MARUTA_KCL = 0x061b
};

#include "game/actors/platform/mountain_rolling_log.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern ResourceDescriptor s_hm_maruta_resources;
extern struct CLPSBlock s_obj_hm_maruta_clps;

extern "C" {
#pragma long_calls on
#pragma long_calls off
}

extern int s_hm_maruta_max_roll_distance;

daObjHmMaruta_c* da_obj_hm_maruta_c_class_init()
{
    return new daObjHmMaruta_c();
}

int daObjHmMaruta_c::init_resources()
{
    return this->init_resources_from(&s_hm_maruta_resources);
}

int daObjHmMaruta_c::Behavior()
{
    return this->update_rolling(&s_hm_maruta_max_roll_distance);
}

int daObjHmMaruta_c::cleanup_resources()
{
    return this->cleanup_resources_from(&s_hm_maruta_resources);
}

ModelFile g_hm_maruta_model_file(ASSET_HM_MARUTA_BMD);
ClsnFile g_hm_maruta_collision_file(ASSET_HM_MARUTA_KCL);

ResourceDescriptor s_hm_maruta_resources = {
    &g_hm_maruta_model_file,
    &g_hm_maruta_collision_file,
    &s_obj_hm_maruta_clps,
};
