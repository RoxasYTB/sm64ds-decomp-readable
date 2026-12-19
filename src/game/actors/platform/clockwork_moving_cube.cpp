enum DaObjCtMecha08CAssetId {
    ASSET_CT_MECHA_OBJ08A_BMD = 0x05c8,
    ASSET_CT_MECHA_OBJ08A_KCL = 0x05c9,
    ASSET_CT_MECHA_OBJ08B_BMD = 0x05ca,
    ASSET_CT_MECHA_OBJ08B_KCL = 0x05cb
};

#include "game/actors/platform/clockwork_moving_cube.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"

#define OBJ_CT_MECHA08_CLSN_SCALE 0x199
#define OBJ_CT_MECHA08_TIMER_STEPS 6
#define OBJ_CT_MECHA08_TIMER_STEP_FRAMES 20
#define OBJ_CT_MECHA08_TIMER_MIN_FRAMES 10

struct CLPSBlock;

extern ModelFileRef g_ct_mecha_obj08_a_model_file;
extern CollisionFileRef g_ct_mecha_obj08_a_collision_file;

enum {
    CLOCK_SETTING_RANDOM = 2,
    CLOCK_SETTING_STOPPED = 3,
    LIFT_TRAVEL = 0x14a000
};

extern CLPSBlock s_obj_ct_mecha08_clps;
struct LiftMotion {
    s32 vert_speed;
    u16 move_timer;
};
extern const LiftMotion s_ct_mecha08_lift_motions[4][2] = {
    { { 0xb000, 0x14 }, { -0x9000, 0x1e } },
    { { 0x12000, 0xf }, { -0xb000, 0xf } },
    { { 0xb000, 0x14 }, { -0x9000, 0x0 } },
    { { 0x0, 0x0 }, { 0x0, 0x0 } },
};
extern u8 g_level_entry_band;

static inline int is_in_range(s32 v, s32 lo, s32 hi)
{
    return v >= lo && v <= hi;
}

static inline s32 Clamp(s32 v, s32 lo, s32 hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

daObjCtMecha08_c* da_obj_ct_mecha08_c_class_init_ct_mecha08_a()
{
    return new daObjCtMecha08_c();
}

daObjCtMecha08_c* da_obj_ct_mecha08_c_class_init_ct_mecha08_b()
{
    return new daObjCtMecha08_c();
}

int daObjCtMecha08_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_ct_mecha_obj08_a_model_file), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(g_ct_mecha_obj08_a_collision_file),
            m_clsn_mat,
            OBJ_CT_MECHA08_CLSN_SCALE,
            m_angle.y,
            s_obj_ct_mecha08_clps
    );

    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_move_dir = 0;

    u8 setting = g_level_entry_band;
    m_move_timer = s_ct_mecha08_lift_motions[setting][m_move_dir].move_timer;
    m_speed.y = s_ct_mecha08_lift_motions[setting][m_move_dir].vert_speed;
    m_terminal_velocity = -FX32_CONST(60);
    return 1;
}

int daObjCtMecha08_c::behavior()
{
    if (g_level_entry_band == CLOCK_SETTING_STOPPED) {
        m_pos.y = m_home_pos.y + LIFT_TRAVEL;
        update_model_pos_and_rot_y();
        if (is_clsn_in_range(0, 0) != 0)
            update_clsn_pos_and_rot();
    } else {
        if (dec_if_above0_short(&m_move_timer) == 0) {
            s32 lower, upper;

            update_pos(0);
            lower = m_home_pos.y;
            upper = lower + LIFT_TRAVEL;
            if (!is_in_range(m_pos.y, lower, upper)) {
                m_pos.y = Clamp(m_pos.y, lower, upper);

                m_move_dir ^= 1;

                int setting = g_level_entry_band;
                u8 d = m_move_dir;
                m_move_timer = s_ct_mecha08_lift_motions[setting][d].move_timer;
                d = m_move_dir;
                m_speed.y = s_ct_mecha08_lift_motions[setting][d].vert_speed;
                if (g_level_entry_band == CLOCK_SETTING_RANDOM) {
                    u32 rnd = random_int_internal(&g_actor_rng.value);
                    m_move_timer = (u16)((rnd % OBJ_CT_MECHA08_TIMER_STEPS) * OBJ_CT_MECHA08_TIMER_STEP_FRAMES
                                         + OBJ_CT_MECHA08_TIMER_MIN_FRAMES);
                }
            }
        }

        update_model_pos_and_rot_y();
        if (is_clsn_in_range(0, 0) != 0)
            update_clsn_pos_and_rot();
    }
    return 1;
}

int daObjCtMecha08_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjCtMecha08_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    g_ct_mecha_obj08_a_model_file.release();
    g_ct_mecha_obj08_a_collision_file.release();
    return 1;
}

ModelFileRef g_ct_mecha_obj08_a_model_file(ASSET_CT_MECHA_OBJ08A_BMD);
ModelFileRef g_ct_mecha_obj08_b_model_file(ASSET_CT_MECHA_OBJ08B_BMD);
CollisionFileRef g_ct_mecha_obj08_a_collision_file(ASSET_CT_MECHA_OBJ08A_KCL);
CollisionFileRef g_ct_mecha_obj08_b_collision_file(ASSET_CT_MECHA_OBJ08B_KCL);
