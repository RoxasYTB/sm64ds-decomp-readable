enum DAObjWcMizuAssetId {
    ASSET_WC_MIZU_BMD = 0x06ca,
    ASSET_WC_MIZU_KCL = 0x06cb
};

#include "audio/sound_player.h"

#include "game/game_common.h"
#include "engine/math/matrix_stack.h"
#include "game/actors/object/wet_dry_water.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "audio/sound_ids.h"

struct BMDFile;
struct KCLFile;

u8 is_area_showing(int idx);

extern ModelFileRef da_obj_wc_obj07_c_model_file;
extern CollisionFileRef da_obj_wc_obj07_c_clsn_file;
#define OBJ_WC_MIZU_LEVEL_COUNT 3
#define OBJ_WC_MIZU_WAVE_HEIGHT 15
extern const int s_wc_mizu_water_levels[OBJ_WC_MIZU_LEVEL_COUNT] = {
    0x0002d000,
    0x003e8000,
    0x00abe000,
};
extern u8 g_level_entry_band;
extern int g_water_height;

extern BTAFile s_obj_wc_mizu_tex_anim;
extern CLPSBlock s_obj_wc_mizu_clps;

daObjWc_Mizu_c* da_obj_wc_mizu_c_class_init()
{
    return new daObjWc_Mizu_c();
}

int daObjWc_Mizu_c::init_resources()
{
    void* m;
    void* k;

    m = dExtSimpleModel_c::load_file(da_obj_wc_obj07_c_model_file);
    m_model.set_file((BMDFile*)m, 1, -1);
    dExtAnmTexSRT_c::prepare(*(BMDFile*)da_obj_wc_obj07_c_model_file.file_ptr, s_obj_wc_mizu_tex_anim);
    m_texture_transformer.set_file(s_obj_wc_mizu_tex_anim, ANIM_LOOP, FX32_ONE, 0);

    m_use_spawn_pos_y = (u8)(create_param & 1);
    if (m_use_spawn_pos_y == 0) {
        unsigned int idx = g_level_entry_band;
        if (idx >= OBJ_WC_MIZU_LEVEL_COUNT)
            idx = OBJ_WC_MIZU_LEVEL_COUNT - 1;
        m_pos.y = s_wc_mizu_water_levels[idx];
    }
    m_target_pos_y = m_pos.y;
    g_water_height = m_pos.y;

    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    k = dBgW_Kc::load_file(da_obj_wc_obj07_c_clsn_file);
    m_mesh_collider.set_file((KCLFile*)k, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_obj_wc_mizu_clps);
    m_mesh_collider.enable_for(this);

    m_true_area_id = m_area_id;
    m_area_id = -1;
    m_phase_angle = 0;

    return 1;
}

int daObjWc_Mizu_c::behavior()
{
    int t;

    m_area_id = -1;

    if (is_area_showing(m_true_area_id) == 0) {
        m_area_id = m_true_area_id;
        if (m_mesh_collider.is_enabled() != 0) {
            m_mesh_collider.disable();
        }
    } else {
        if (m_mesh_collider.is_enabled() == 0) {
            m_mesh_collider.enable_for(this);
        }
    }

    t = m_target_pos_y;
    if (m_pos.y != t) {
        if (m_pos.y < t) {
            m_pos.y += FX32_CONST(10);
            if (m_pos.y > m_target_pos_y)
                m_pos.y = m_target_pos_y;
        } else {
            m_pos.y -= FX32_CONST(10);
            if (m_pos.y < m_target_pos_y)
                m_pos.y = m_target_pos_y;
        }
    }

    if (m_pos.y != m_prev_pos.y) {
        m_sound_id = Audio::play_long(
                m_sound_id, NCS_SEQARC_SCENE, NCS_SE_SCL_WATERLEVEL_UPDOWN, m_cam_space_pos, 0
        );
    }

    m_phase_angle += DEG(2.8125);
    m_water_height = FX_SinIdx((u16)m_phase_angle >> 4) * OBJ_WC_MIZU_WAVE_HEIGHT + m_pos.y;
    g_water_height = m_water_height;
    update_model_transform();
    update_clsn_transform();
    m_texture_transformer.speed = FX32_ONE;
    m_texture_transformer.advance();
    return 1;
}

int daObjWc_Mizu_c::render()
{
    m_texture_transformer.refresh_frame(m_model.data);
    m_model.render(0);
    return 1;
}

int daObjWc_Mizu_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    da_obj_wc_obj07_c_model_file.release();
    da_obj_wc_obj07_c_clsn_file.release();
    return 1;
}

void daObjWc_Mizu_c::update_model_transform()
{
    matrix4_x3_from_translation(&m_model.mat4x3, m_pos.x >> 3, m_water_height >> 3, m_pos.z >> 3);
}

void daObjWc_Mizu_c::update_clsn_transform()
{
    m_clsn_mat = m_model.mat4x3;
    m_clsn_mat.t.x = m_pos.x;
    m_clsn_mat.t.y = m_water_height;
    m_clsn_mat.t.z = m_pos.z;
    m_mesh_collider.transform(m_clsn_mat, m_angle.y);
}

ModelFileRef da_obj_wc_obj07_c_model_file(ASSET_WC_MIZU_BMD);
CollisionFileRef da_obj_wc_obj07_c_clsn_file(ASSET_WC_MIZU_KCL);
