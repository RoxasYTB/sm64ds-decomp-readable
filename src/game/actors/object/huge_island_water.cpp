enum DAObjTdWaterAssetId {
    ASSET_TD_OBJ_WATER_BMD = 0x06b7,
    ASSET_TD_OBJ_WATER_KCL = 0x06b8
};

#include "game/game_common.h"
#include "game/actors/object/huge_island_water.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_mesh.h"
#include "game/stage/stage_events.h"

#include "engine/animation/texture_srt_anim_file.h"
#include "game/actor/spawn_params.h"

#define OBJ_TD_WATER_DRAIN_EVENT_BIT 0xe
#define OBJ_TD_WATER_TD_OBJ_WATER_POLYGON_ID 0x14

struct KCLFile;

extern ModelFileRef g_td_obj_water_model_file;
extern CollisionFileRef g_td_obj_water_collision_file;

extern BTAFile s_obj_td_water_tex_anim;
extern CLPSBlock s_obj_td_water_clps;

daObjTdWater_c* da_obj_td_water_c_class_init(void)
{
    return new daObjTdWater_c();
}

s32 daObjTdWater_c::init_resources()
{
    m_model.set_file(
            dExtSimpleModel_c::load_file(g_td_obj_water_model_file), 1, OBJ_TD_WATER_TD_OBJ_WATER_POLYGON_ID
    );

    dExtAnmTexSRT_c::prepare(*(BMDFile*)g_td_obj_water_model_file.file_ptr, s_obj_td_water_tex_anim);
    m_texture_transformer.set_file(s_obj_td_water_tex_anim, ANIM_LOOP, FX32_ONE, 0);

    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    KCLFile* kcl = dBgW_Kc::load_file(g_td_obj_water_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_obj_td_water_clps);
    m_mesh_collider.enable_for(this);

    return Event::get_bit(OBJ_TD_WATER_DRAIN_EVENT_BIT) == 0;
}

s32 daObjTdWater_c::behavior()
{
    m_texture_transformer.speed = FX32_ONE;
    m_texture_transformer.advance();

    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    return 1;
}

s32 daObjTdWater_c::render()
{
    m_texture_transformer.refresh_frame(m_model.data);
    m_model.render(0);
    return 1;
}

s32 daObjTdWater_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    g_td_obj_water_model_file.release();
    g_td_obj_water_collision_file.release();
    return 1;
}

ModelFileRef g_td_obj_water_model_file(ASSET_TD_OBJ_WATER_BMD);
CollisionFileRef g_td_obj_water_collision_file(ASSET_TD_OBJ_WATER_KCL);

extern "C" {
u32 s_td_water_bss_tail[1];
}

extern "C" SpawnInfo<daObjTdWater_c> g_profile_td_water = {
    da_obj_td_water_c_class_init, 107, 269, 0x00000000, 0x00064000, 0x00258000, 0x01f40000, 0x00050000
};

#pragma explicit_zero_data on
extern "C" u32 s_td_water_zero_data[7] = { 0, 0, 0, 0, 0, 0, 0 };
#pragma explicit_zero_data off
