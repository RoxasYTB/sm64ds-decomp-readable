#include "game/actor/spawn_params.h"
#include "game/actors/platform/lava_falling_block.h"
#include "engine/file/shared_file_ref.h"

struct CLPSBlock;

#include "engine/file/resource_spec.h"

extern "C" ResourceDescriptor s_fl_fall_block_resources;
extern CLPSBlock s_fl_fall_block_clps_block;

daObjFl_Fall_Block_c *da_obj_fl_fall_block_c_class_init() {
    return new daObjFl_Fall_Block_c();
}

int daObjFl_Fall_Block_c::init_resources() {
    return init_resources_from(&s_fl_fall_block_resources);
}

int daObjFl_Fall_Block_c::cleanup_resources() {
    return cleanup_resources_from(&s_fl_fall_block_resources);
}

enum DaObjFlFallBlockCAssetId {
    ASSET_FL_KUZURE_BMD = 0x05f9,
    ASSET_FL_KUZURE_KCL = 0x05fa
};

ModelFile g_fl_kuzure_model_file(ASSET_FL_KUZURE_BMD);
ClsnFile g_fl_kuzure_collision_file(ASSET_FL_KUZURE_KCL);
ResourceDescriptor s_fl_fall_block_resources = {
    &g_fl_kuzure_model_file,
    &g_fl_kuzure_collision_file,
    &s_fl_fall_block_clps_block,
};

extern "C" SpawnInfo<daObjFl_Fall_Block_c> g_profile_fl_kuzure = {da_obj_fl_fall_block_c_class_init,
                                                                  83,
                                                                  291,
                                                                  0x00000002,
                                                                  0x00060000,
                                                                  0x00150000,
                                                                  0x01000000,
                                                                  0x00000000};
