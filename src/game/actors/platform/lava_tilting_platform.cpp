enum DAObjFlGuraAssetId { ASSET_FL_GURA_BMD = 0x05f3, ASSET_FL_GURA_KCL = 0x05f4 };

#include "engine/collision/surface_params.h"
#include "game/actors/platform/lava_tilting_platform.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern const ResourceDescriptor s_fl_gura_resources;

daObjFl_Gura_c *da_obj_fl_gura_c_class_init() {
    return new daObjFl_Gura_c();
}

extern "C" SpawnInfo<daObjFl_Gura_c> g_profile_fl_gura = {
    da_obj_fl_gura_c_class_init,
    0x0048,
    0x0118,
    2,
    0x00080000,
    0x001a0000,
    0x02000000,
    0,
};

s32 daObjFl_Gura_c::init_resources() {
    return init_resources_from((ResourceDescriptor *)&s_fl_gura_resources);
}

s32 daObjFl_Gura_c::cleanup_resources() {
    return cleanup_resources_from((ResourceDescriptor *)&s_fl_gura_resources);
}

ModelFile g_fl_gura_model_file(ASSET_FL_GURA_BMD);
ClsnFile g_fl_gura_collision_file(ASSET_FL_GURA_KCL);

CLPSBlock s_fl_gura_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    {{CLPS_W0(0, 2, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, {CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY},
};

extern const ResourceDescriptor s_fl_gura_resources = {&g_fl_gura_model_file, &g_fl_gura_collision_file,
                                                       &s_fl_gura_clps_block};
