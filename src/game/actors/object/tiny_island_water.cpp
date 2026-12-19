#define OBJ_TT_WATER_POLYGON_ID 0x14
#define OBJ_TT_WATER_DRAIN_EVENT_BIT 0xe
enum DaObjTtWaterCAssetId {
    ASSET_TT_OBJ_WATER_BMD = 0x06c7,
    ASSET_TT_OBJ_WATER_KCL = 0x06c8
};

#include "game/actors/object/tiny_island_water.h"
#include "engine/file/shared_file_ref.h"
#include "menu/hud/minimap.h"
#include "audio/sound_player.h"
#include "game/stage/stage_events.h"
#include "audio/sound_ids.h"

extern ModelFileRef g_tt_obj_water_model_file;
extern CollisionFileRef g_tt_obj_water_collision_file;

extern BTAFile s_obj_tt_water_tex_anim;
extern CLPSBlock s_obj_tt_water_clps;

#pragma defer_codegen off

daObjTtWater_c::~daObjTtWater_c()
{ }

int daObjTtWater_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_tt_obj_water_model_file.release();
    g_tt_obj_water_collision_file.release();
    return 1;
}

int daObjTtWater_c::render()
{
    m_texture_transformer.refresh_frame(m_model.data);
    m_model.render(0);
    return 1;
}

int daObjTtWater_c::behavior()
{
    if (Event::get_bit(OBJ_TT_WATER_DRAIN_EVENT_BIT)) {
        if (m_pos.y <= m_min_pos_y) {
            if (Audio::play_secret_sound(this, &m_sound_timer))
                mark_for_destruction();
        } else {
            m_pos.y -= FX32_ONE;
            m_sound_id = Audio::play_long(
                    m_sound_id, NCS_SEQARC_SCENE, NCS_SE_SCL_WATERLEVEL_UPDOWN, m_cam_space_pos, 0
            );
            if (m_pos.y <= m_min_pos_y) {
                m_pos.y = m_min_pos_y;
                dMap_c::update_level_specific();
            }
        }
    }
    m_texture_transformer.speed = FX32_ONE;
    m_texture_transformer.advance();
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    return 1;
}

int daObjTtWater_c::init_resources()
{
    BMDFile* m = dExtSimpleModel_c::load_file(g_tt_obj_water_model_file);
    m_model.set_file(m, 1, OBJ_TT_WATER_POLYGON_ID);
    dExtAnmTexSRT_c::prepare(*(BMDFile*)g_tt_obj_water_model_file.file_ptr, s_obj_tt_water_tex_anim);
    m_texture_transformer.set_file(s_obj_tt_water_tex_anim, ANIM_LOOP, FX32_ONE, 0);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    KCLFile* mc = dBgW_Kc::load_file(g_tt_obj_water_collision_file);
    m_mesh_collider.set_file(mc, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_obj_tt_water_clps);
    m_mesh_collider.enable_for(this);
    m_min_pos_y = m_pos.y - FX32_CONST(60);
    return Event::get_bit(OBJ_TT_WATER_DRAIN_EVENT_BIT) == 0;
}

daObjTtWater_c* da_obj_tt_water_c_class_init()
{
    return new daObjTtWater_c();
}

ModelFileRef g_tt_obj_water_model_file(ASSET_TT_OBJ_WATER_BMD);
CollisionFileRef g_tt_obj_water_collision_file(ASSET_TT_OBJ_WATER_KCL);
