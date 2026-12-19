enum DAObjTdFutaAssetId {
    ASSET_TD_OBJ_FUTA_BMD = 0x06b5,
    ASSET_TD_OBJ_FUTA_KCL = 0x06b6
};

#include "game/actors/object/huge_island_cover.h"
#include "engine/file/shared_file_ref.h"
#include "game/stage/stage_events.h"
#include "game/actor/spawn_params.h"

#define OBJ_TD_FUTA_DRAIN_EVENT_BIT 0xe
#define OBJ_TD_FUTA_CLSN_SCALE 0x199

struct KCLFile;

extern CollisionFileRef g_td_obj_futa_collision_file;
extern ModelFileRef g_td_obj_futa_model_file;
extern CLPSBlock s_obj_td_futa_clps;

daObjTdFuta_c* da_obj_td_futa_c_class_init()
{
    return new daObjTdFuta_c();
}

s32 daObjTdFuta_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_td_obj_futa_model_file), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    KCLFile* kcl = dBgW_Kc::load_file(g_td_obj_futa_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, OBJ_TD_FUTA_CLSN_SCALE, m_angle.y, s_obj_td_futa_clps);

    return Event::get_bit(OBJ_TD_FUTA_DRAIN_EVENT_BIT) == 0;
}

s32 daObjTdFuta_c::behavior()
{
    is_clsn_in_range(0, 0);
    return 1;
}

s32 daObjTdFuta_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjTdFuta_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    g_td_obj_futa_model_file.release();
    g_td_obj_futa_collision_file.release();
    return 1;
}

ModelFileRef g_td_obj_futa_model_file(ASSET_TD_OBJ_FUTA_BMD);
CollisionFileRef g_td_obj_futa_collision_file(ASSET_TD_OBJ_FUTA_KCL);

extern "C" SpawnInfo<daObjTdFuta_c> g_profile_td_futa = {
    da_obj_td_futa_c_class_init, 106, 268, 0x00000006, 0x00064000, 0x000fa000, 0x00c80000, 0x00640000
};
