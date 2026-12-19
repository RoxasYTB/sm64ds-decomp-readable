enum DAObjThFallBlockAssetId {
    ASSET_TH_DOWN_B_BMD = 0x06b9,
    ASSET_TH_DOWN_B_KCL = 0x06ba
};

#include "engine/collision/surface_params.h"
#include "game/actors/platform/mansion_falling_block.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern ResourceDescriptor s_th_fall_block_resources;

daObjTh_Fall_Block_c* da_obj_th_fall_block_c_class_init()
{
    return new daObjTh_Fall_Block_c();
}

s32 daObjTh_Fall_Block_c::init_resources()
{
    return init_resources_from(&s_th_fall_block_resources);
}

s32 daObjTh_Fall_Block_c::cleanup_resources()
{
    return cleanup_resources_from(&s_th_fall_block_resources);
}

ModelFile g_th_down_b_model_file(ASSET_TH_DOWN_B_BMD);
ClsnFile g_th_down_b_collision_file(ASSET_TH_DOWN_B_KCL);
CLPSBlock s_th_fall_block_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};
CLPSBlock s_casket_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY },
};
ResourceDescriptor s_th_fall_block_resources = {
    &g_th_down_b_model_file,
    &g_th_down_b_collision_file,
    &s_th_fall_block_clps_block,
};
