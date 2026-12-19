enum DaObjCtMecha03CAssetId {
    ASSET_CT_MECHA_OBJ03_BMD = 0x05bc,
    ASSET_CT_MECHA_OBJ03_KCL = 0x05bd
};

#include "game/game_common.h"
#include "game/actors/platform/clockwork_pendulum.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "audio/sound_ids.h"

#define OBJ_CT_MECHA03_SHADOW_ALPHA 15
#define OBJ_CT_MECHA03_FAST_ODDS 3
#define OBJ_CT_MECHA03_ACCEL_NORMAL 0xd
#define OBJ_CT_MECHA03_ACCEL_STRONG 0x2a
#define OBJ_CT_MECHA03_PAUSE_MIN_FRAMES 3
#define OBJ_CT_MECHA03_SOUND_LEAD_FRAMES 15

#define CLOCK_SETTING_SLOW 0
#define CLOCK_SETTING_FAST 1
#define CLOCK_SETTING_RANDOM 2
#define CLOCK_SETTING_STOPPED 3

struct CLPSBlock;

extern u8 g_level_entry_band;
extern const s16 s_ttc_pendulum_initial_accels[4] = {
    13,
    22,
    13,
    0,
};
extern ModelFileRef g_ct_mecha_obj03_model_file;
extern CollisionFileRef g_ct_mecha_obj03_collision_file;
extern CLPSBlock s_obj_ct_mecha03_clps;

daObjCtMecha03_c* da_obj_ct_mecha03_c_class_init()
{
    return new daObjCtMecha03_c();
}

int daObjCtMecha03_c::init_resources()
{
    void* bmd;
    void* kcl;

    bmd = dExtSimpleModel_c::load_file(g_ct_mecha_obj03_model_file);
    m_model.set_file((BMDFile*)bmd, 1, -1);
    m_shadow_model.init_cuboid();

    m_swing_dir = 1;
    m_swing_accel = s_ttc_pendulum_initial_accels[g_level_entry_band];
    m_swing_angle = DEG(35.706);
    m_angle.z = m_swing_angle;

    update_model_matrix();
    update_clsn_pos_and_rot();

    kcl = dBgW_Kc::load_file(g_ct_mecha_obj03_collision_file);
    m_mesh_collider.set_file((KCLFile*)kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_obj_ct_mecha03_clps);

    m_mesh_collider.set_clip_radius(FX32_CONST(768));
    m_mesh_collider.set_clip_offset_y(-FX32_CONST(512));

    if (g_level_entry_band != CLOCK_SETTING_STOPPED) {
        m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    }
    return 1;
}

int daObjCtMecha03_c::behavior()
{
    if (g_level_entry_band != CLOCK_SETTING_STOPPED) {
        if (m_sound_timer != 0) {
            if (dec_if_above0_short(&m_sound_timer) == 0) {
                Audio::play_bank3(NCS_SE_SCT_FURIKO, m_cam_space_pos);
            }
        }
        if (dec_if_above0_short(&m_pause_timer) == 0) {
            {
                short vx = m_swing_dir;
                short vy = m_swing_angle;
                if (vy * vx > 0) {
                    vx = -vx;
                    m_swing_dir = vx;
                }
                m_swing_speed += m_swing_accel * m_swing_dir;
            }
            if (g_level_entry_band == CLOCK_SETTING_RANDOM && m_swing_speed == 0) {
                u32 roll = random_int_internal(&g_actor_rng.value);
                if (roll % OBJ_CT_MECHA03_FAST_ODDS != 0)
                    m_swing_accel = OBJ_CT_MECHA03_ACCEL_NORMAL;
                else
                    m_swing_accel = OBJ_CT_MECHA03_ACCEL_STRONG;
                if ((roll & 1) == 0) {
                    m_pause_timer = (roll >> 0x1b) + OBJ_CT_MECHA03_PAUSE_MIN_FRAMES;
                }
            }
            if (m_swing_speed == 0) {
                m_sound_timer = m_pause_timer + OBJ_CT_MECHA03_SOUND_LEAD_FRAMES;
            }
            m_swing_angle += m_swing_speed;
        }
        m_angle.z = m_swing_angle;
    }

    update_model_matrix();
    update_shadow();
    if (is_clsn_in_range(FX32_CONST(768), -FX32_CONST(512)) != 0)
        update_clsn_pos_and_rot();
    return 1;
}

int daObjCtMecha03_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjCtMecha03_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    g_ct_mecha_obj03_model_file.release();
    g_ct_mecha_obj03_collision_file.release();
    return 1;
}

int daObjCtMecha03_c::update_model_matrix()
{
    matrix4_x3_from_rotation_zxy_ext(&m_model.mat4x3, 0, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    int z = m_pos.z >> 3;
    m_model.mat4x3.t.z = z;
    return z;
}

void daObjCtMecha03_c::update_shadow()
{
    FxVec3 arm_offset;
    FxVec3 bob_pos;
    FxVec3 pos;
    arm_offset.y = 0;
    arm_offset.y = -FX32_CONST(800);
    bob_pos.x = 0;
    bob_pos.y = 0;
    bob_pos.z = 0;
    arm_offset.x = 0;
    arm_offset.z = 0;
    matrix4_x3_from_rotation_zxy_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    MTX_MultVec43(&arm_offset, &g_scratch_mtx, &bob_pos);
    VEC_Add(&bob_pos, &m_pos, &bob_pos);
    {
        int bob_y = bob_pos.y;
        pos.x = bob_pos.x;
        pos.z = bob_pos.z;
        pos.y = bob_y;
        pos.y = bob_y - FX32_CONST(200);
    }
    dBgCh_Gnd rc;
    rc.set_obj_and_pos(pos, 0);
    m_ground_y = pos.y;
    if (rc.detect_clsn())
        m_ground_y = rc.clsn_y;
    matrix4_x3_from_rotation_y(&m_shadow_mat, m_angle.y);
    m_shadow_mat.t.x = bob_pos.x >> 3;
    m_shadow_mat.t.y = m_ground_y >> 3;
    m_shadow_mat.t.z = bob_pos.z >> 3;
    drop_shadow_scale_xyz(
            m_shadow_model,
            m_shadow_mat,
            FX32_CONST(300),
            FX32_CONST(300),
            FX32_CONST(120),
            OBJ_CT_MECHA03_SHADOW_ALPHA
    );
}

ModelFileRef g_ct_mecha_obj03_model_file(ASSET_CT_MECHA_OBJ03_BMD);
CollisionFileRef g_ct_mecha_obj03_collision_file(ASSET_CT_MECHA_OBJ03_KCL);
