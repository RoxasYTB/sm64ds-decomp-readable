enum DAObjBSwdoorAssetId {
    ASSET_B_ANA_SHUTTER_BMD = 0x05a3,
    ASSET_B_ANA_SHUTTER_KCL = 0x05a4
};

#include "game/actors/object/battlefield_shutter.h"
#include "engine/file/shared_file_ref.h"

#include "engine/file/resource_spec.h"

extern ResourceSpec s_switch_door_resources;

daObjBSwdoor_c* da_obj_b_swdoor_c_class_init()
{
    return new daObjBSwdoor_c();
}

s32 daObjBSwdoor_c::init_resources()
{
    s32 r = init_resources_from(&s_switch_door_resources);
    m_mesh_collider.enable_for(this);
    return r;
}

s32 daObjBSwdoor_c::behavior()
{
    s32 r = update_shutter();
    update_clsn_pos_and_rot();
    return r;
}

#pragma long_calls on
s32 daObjBSwdoor_c::cleanup_resources()
{
    return cleanup_resources_from(&s_switch_door_resources);
}
#pragma long_calls off

ModelFileRef g_b_ana_shutter_model_file(ASSET_B_ANA_SHUTTER_BMD);
CollisionFileRef g_b_ana_shutter_collision_file(ASSET_B_ANA_SHUTTER_KCL);
