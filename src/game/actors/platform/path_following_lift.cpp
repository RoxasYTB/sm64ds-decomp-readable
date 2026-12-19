#include "game/actors/platform/path_following_lift.h"
#include "game/game_mode.h"
#include "game/stage/area_ids.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define OBJ_PATH_LIFT_BLINK_FRAMES 0x5a
#define OBJ_PATH_LIFT_INIT_RESOURCES_TIMER_FRAMES 180

#define OBJ_PATH_LIFT_SHADOW_ALPHA 15

extern CLPSBlock g_path_lift_clps;
extern signed char g_current_sublevel;
extern unsigned char g_game_mode;

extern ModelFileRef g_kokuten_model_file;

enum DaObjPathLiftCAssetId {
    ASSET_OBJ_PATHLIFT_BMD = 0x9c0d,
    ASSET_OBJ_PATHLIFT_KCL = 0x9c0e
};

extern ModelFileRef g_obj_pathlift_model_file;
extern CollisionFileRef g_obj_pathlift_collision_file;

daObjPathLift_c* da_obj_path_lift_c_class_init()
{
    return new daObjPathLift_c();
}

extern "C" SpawnInfo<daObjPathLift_c> g_profile_path_lift = {
    da_obj_path_lift_c_class_init, 0x001f, 0x012b, 0x00000002, 0, 0x00300000, 0x01000000, 0x01000000,
};

int daObjPathLift_c::init_resources()
{
    FxVec3 pos;
    dExtSimpleModel_c::load_file(g_kokuten_model_file);
    m_model.set_file(dExtSimpleModel_c::load_file(g_obj_pathlift_model_file), 1, -1);
    m_shadow_model.init_cuboid();
    update_model_matrix();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(g_obj_pathlift_collision_file),
            m_clsn_mat,
            FX32_CONST(1.0),
            m_angle.y,
            g_path_lift_clps
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);
    m_path_speed = FX32_CONST(10);
    m_horz_speed = m_path_speed;
    base_init_resources();
    m_path_direction = 1;
    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    pos.y -= FX32_CONST(20);
    {
        dBgCh_Gnd rg;
        int b;
        rg.set_obj_and_pos(pos, 0);
        m_ground_y = pos.y;
        if (rg.detect_clsn() != 0)
            m_ground_y = rg.clsn_y;
        m_respawn_after_fall = 1;
        b = (g_game_mode == GAME_MODE_VS);
        if (b)
            m_timer = OBJ_PATH_LIFT_INIT_RESOURCES_TIMER_FRAMES;
    }
    return 1;
}

static inline int IsVsMode(void)
{
    return g_game_mode == GAME_MODE_VS;
}

int daObjPathLift_c::behavior()
{
    update_path_models();
    base_behavior();
    if (vec3_dist(&m_pos, &m_prev_pos) != 0) {
        if (dec_if_above0_byte(&m_timer) == 0) {
            m_sound_handle
                    = Audio::play_long(m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_MOVE, m_cam_space_pos, 0);
        }
    }
    update_model_matrix();
    update_clsn_pos_and_rot();
    update_shadow();
    m_mesh_collider.set_clip_radius(FX32_CONST(336));
    m_mesh_collider.set_clip_offset_y(FX32_ONE);
    if (IsVsMode()) {
        if (m_mesh_collider.is_enabled() == 0) {
            m_mesh_collider.enable_for(this);
        }
    } else {
        is_clsn_in_range(0, 0);
    }
    return 1;
}

int daObjPathLift_c::render()
{
    unsigned short h = m_wait_timer;
    if (h < OBJ_PATH_LIFT_BLINK_FRAMES) {
        if (h & 1)
            return 1;
    }
    render_path_models();
    m_model.render(0);
    return 1;
}

int daObjPathLift_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_kokuten_model_file.release();
    g_obj_pathlift_model_file.release();
    g_obj_pathlift_collision_file.release();
    return 1;
}

int daObjPathLift_c::update_model_matrix()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, 0);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    int z = m_pos.z >> 3;
    m_model.mat4x3.t.z = z;
    return z;
}

void daObjPathLift_c::update_shadow()
{
    int scale_z;
    int y_off;
    int ground_depth;
    int sinVal;
    int cosVal;
    int t;

    if (g_current_sublevel == SUBLEVEL_CAVE)
        return;
    if (m_ground_y > m_pos.y)
        return;

    ground_depth = (m_pos.y - m_ground_y) + FX32_CONST(100);

    sinVal = FX_SinIdx((u16)m_angle.x >> 4);
    y_off = FX_MUL(sinVal, FX32_CONST(380));
    if (y_off < 0)
        y_off = -y_off;
    cosVal = FX_CosIdx((u16)m_angle.x >> 4);
    scale_z = FX_MUL(cosVal, FX32_CONST(380));
    if (scale_z < 0)
        scale_z = -scale_z;

    matrix4_x3_from_rotation_y(&m_shadow_mat, m_angle.y);
    m_shadow_mat.t.x = m_pos.x >> 3;
    m_shadow_mat.t.y = (m_pos.y - y_off) >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;

    t = g_game_mode == GAME_MODE_VS;
    if (t != false) {
        drop_shadow_scale_xyz(
                m_shadow_model,
                m_shadow_mat,
                FX32_CONST(280),
                FX32_CONST(2000),
                scale_z,
                OBJ_PATH_LIFT_SHADOW_ALPHA
        );
    } else {
        drop_shadow_scale_xyz(
                m_shadow_model,
                m_shadow_mat,
                FX32_CONST(280),
                ground_depth,
                scale_z,
                OBJ_PATH_LIFT_SHADOW_ALPHA
        );
    }
}

ModelFileRef g_obj_pathlift_model_file(ASSET_OBJ_PATHLIFT_BMD);
CollisionFileRef g_obj_pathlift_collision_file(ASSET_OBJ_PATHLIFT_KCL);
