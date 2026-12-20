#include "engine/collision/surface_params.h"
#include "game/actors/object/basement_water.h"
#include "engine/file/shared_file_ref.h"
#include "menu/hud/minimap.h"
#include "audio/sound_player.h"
#include "engine/save/save_section.h"

#define OBJ_C0_WATER_C0_WATER_POLYGON_ID 0x14

struct BMDFile;
#include "engine/animation/texture_srt_anim_file.h"
#include "audio/sound_ids.h"

struct KCLFile;

enum DaObjC0WaterCAssetId {
    ASSET_C0_WATER_BMD = 0x05ab,
    ASSET_C0_WATER_KCL = 0x05ac
};

extern ModelFileRef g_c0_water_model_file;
extern CollisionFileRef g_c0_water_collision_file;

extern BTAFile s_obj_c0_water_tex_anim;
extern CLPSBlock s_obj_c0_water_clps;

extern int g_water_height;

daObjC0Water_c* da_obj_c0_water_c_class_init()
{
    return new daObjC0Water_c();
}

int daObjC0Water_c::init_resources()
{
    dExtSimpleModel_c::load_file(g_c0_water_model_file);
    dBgW_Kc::load_file(g_c0_water_collision_file);
    m_model.set_file((BMDFile*)g_c0_water_model_file.file_ptr, 1, OBJ_C0_WATER_C0_WATER_POLYGON_ID);
    dExtAnmTexSRT_c::prepare(*(BMDFile*)g_c0_water_model_file.file_ptr, s_obj_c0_water_tex_anim);
    m_texture_transformer.set_file(s_obj_c0_water_tex_anim, ANIM_LOOP, FX32_ONE, 0);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            (KCLFile*)g_c0_water_collision_file.file_ptr,
            m_clsn_mat,
            FX32_CONST(1.0),
            m_angle.y,
            s_obj_c0_water_clps
    );
    m_mesh_collider.enable_for(this);
    m_lowered_y = m_pos.y - FX32_CONST(1200);
    if (g_save_block.file.event_flags & FILE_EVENT_BASEMENT_WATER_DRAINED) {
        m_pos.y = m_lowered_y;
    }
    return 1;
}

int daObjC0Water_c::behavior()
{
    if (m_was_just_drained != 0)
        Audio::play_secret_sound(this, &m_sound_timer);
    if (m_pos.y <= m_lowered_y) {
        m_pos.y = m_lowered_y;
    } else if (g_save_block.file.event_flags & FILE_EVENT_BASEMENT_WATER_DRAINED) {
        m_sound_id = Audio::play_long(
                m_sound_id, NCS_SEQARC_SCENE, NCS_SE_SCL_WATERLEVEL_UPDOWN, m_cam_space_pos, 0
        );
        m_pos.y -= FX32_CONST(5);
        m_was_just_drained = 1;
        if (m_pos.y <= m_lowered_y) {
            m_pos.y = m_lowered_y;
            dMap_c::update_level_specific();
        }
    }
    g_water_height = m_pos.y;
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_texture_transformer.speed = FX32_ONE;
    m_texture_transformer.advance();
    return 1;
}

int daObjC0Water_c::render()
{
    m_texture_transformer.refresh_frame(m_model.data);
    m_model.render(0);
    return 1;
}

int daObjC0Water_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_c0_water_model_file.release();
    g_c0_water_collision_file.release();
    return 1;
}

ModelFileRef g_c0_water_model_file(ASSET_C0_WATER_BMD);
CollisionFileRef g_c0_water_collision_file(ASSET_C0_WATER_KCL);

extern "C" {
u32 s_c0_water_bss_tail[4];
}
