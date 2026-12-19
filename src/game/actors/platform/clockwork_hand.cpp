enum DaObjCtMecha10CAssetId {
    ASSET_CT_MECHA_OBJ10_BMD = 0x05ce,
    ASSET_CT_MECHA_OBJ10_KCL = 0x05cf,
    ASSET_CT_MECHA_OBJ12L_BMD = 0x05d2,
    ASSET_CT_MECHA_OBJ12S_BMD = 0x05d3
};

#include "game/actors/platform/clockwork_hand.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"

#define OBJ_CT_MECHA10_TURN_STEP 0xc8
#define OBJ_CT_MECHA10_REVERSE_ODDS 3
#define OBJ_CT_MECHA10_FORWARD_STEPS_MASK 3
#define OBJ_CT_MECHA10_HOLD_FORWARD_STEP_FRAMES 60
#define OBJ_CT_MECHA10_HOLD_FORWARD_MIN_FRAMES 90
#define OBJ_CT_MECHA10_HOLD_REVERSE_STEP_FRAMES 30
#define OBJ_CT_MECHA10_PAUSE_STEPS 3
#define OBJ_CT_MECHA10_PAUSE_STEP_FRAMES 20
#define OBJ_CT_MECHA10_PAUSE_MIN_FRAMES 10

enum {
    ACTOR_CT_MECHA10 = 0x77,
    ACTOR_CT_MECHA12L = 0x79,
    CLOCK_SETTING_RANDOM = 2,
    CLOCK_SETTING_STOPPED = 3
};

extern ModelFileRef g_ct_mecha_obj12_s_model_file;
extern CollisionFileRef g_ct_mecha_obj10_collision_file;
extern ModelFileRef g_ct_mecha_obj12_l_model_file;
extern ModelFileRef g_ct_mecha_obj10_model_file;
extern CLPSBlock s_obj_ct_mecha10_clps;

extern const s16 s_ttc2_d_rotator_speeds[2] = { 0xfbbc, 0xf334 };

extern const s16 s_ct_mecha10_step_timers[2][4] = {
    { 20, 5, 5, 0 },
    { 20, 5, 5, 0 },
};
extern u8 g_level_entry_band;

daObjCtMecha10_c* da_obj_ct_mecha10_c_class_init_ct_mecha10()
{
    return new daObjCtMecha10_c();
}

daObjCtMecha10_c* da_obj_ct_mecha10_c_class_init_ct_mecha12_l()
{
    return new daObjCtMecha10_c();
}

daObjCtMecha10_c* da_obj_ct_mecha10_c_class_init_ct_mecha12_s()
{
    return new daObjCtMecha10_c();
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

int daObjCtMecha10_c::init_resources()
{
    if (is_actor_id(this, ACTOR_CT_MECHA10)) {
        m_model.set_file(dExtSimpleModel_c::load_file(g_ct_mecha_obj10_model_file), 1, -1);
        update_model_pos_and_rot_y();
        update_clsn_pos_and_rot();
        m_mesh_collider.set_file(
                dBgW_Kc::load_file(g_ct_mecha_obj10_collision_file),
                m_clsn_mat,
                FX32_ONE,
                m_angle.y,
                s_obj_ct_mecha10_clps
        );
        m_mesh_collider.set_edge_tolerance_shift(0);
        m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);
        m_rotation_state = 0;
    } else {
        if (is_actor_id(this, ACTOR_CT_MECHA12L))
            m_model.set_file(dExtSimpleModel_c::load_file(g_ct_mecha_obj12_l_model_file), 1, -1);
        else
            m_model.set_file(dExtSimpleModel_c::load_file(g_ct_mecha_obj12_s_model_file), 1, -1);
        update_model_pos_and_rot_y();
        m_rotation_state = 1;
    }

    m_step_timer = s_ct_mecha10_step_timers[m_rotation_state][g_level_entry_band];
    m_angle_y_step = s_ttc2_d_rotator_speeds[m_rotation_state];
    m_unused_angle_y_step = s_ttc2_d_rotator_speeds[m_rotation_state];
    return 1;
}

int daObjCtMecha10_c::behavior()
{
    if (g_level_entry_band == CLOCK_SETTING_STOPPED) {
        update_model_pos_and_rot_y();
        if (m_rotation_state == 0 && is_clsn_in_range(0, 0))
            update_clsn_pos_and_rot();
        return 1;
    }

    if (approach_linear(m_angle.y, m_target_angle_y, OBJ_CT_MECHA10_TURN_STEP)
        && dec_if_above0_short(&m_step_timer) == 0) {
        m_target_angle_y += m_angle_y_step;

        u8 setting = g_level_entry_band;
        m_step_timer = s_ct_mecha10_step_timers[m_rotation_state][setting];
        if (setting == CLOCK_SETTING_RANDOM) {
            u32 rnd = random_int_internal(&g_actor_rng.value);
            if (dec_if_above0_short(&m_dir_timer) == 0) {
                if (rnd % OBJ_CT_MECHA10_REVERSE_ODDS != 0) {
                    m_angle_y_step = s_ttc2_d_rotator_speeds[m_rotation_state];
                    m_dir_timer = (rnd & OBJ_CT_MECHA10_FORWARD_STEPS_MASK)
                                    * OBJ_CT_MECHA10_HOLD_FORWARD_STEP_FRAMES
                            + OBJ_CT_MECHA10_HOLD_FORWARD_MIN_FRAMES;
                } else {
                    m_angle_y_step = -s_ttc2_d_rotator_speeds[m_rotation_state];
                    m_dir_timer = ((rnd % OBJ_CT_MECHA10_REVERSE_ODDS) + 1)
                            * OBJ_CT_MECHA10_HOLD_REVERSE_STEP_FRAMES;
                }
            }
            m_step_timer = (rnd % OBJ_CT_MECHA10_PAUSE_STEPS) * OBJ_CT_MECHA10_PAUSE_STEP_FRAMES
                    + OBJ_CT_MECHA10_PAUSE_MIN_FRAMES;
        }
    }

    update_model_pos_and_rot_y();
    if (m_rotation_state == 0 && is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();
    return 1;
}

int daObjCtMecha10_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjCtMecha10_c::cleanup_resources()
{
    if (m_rotation_state == 0) {
        if (m_mesh_collider.is_enabled())
            m_mesh_collider.disable();
        g_ct_mecha_obj10_model_file.release();
        g_ct_mecha_obj10_collision_file.release();
    } else {
        if (is_actor_id(this, ACTOR_CT_MECHA12L))
            g_ct_mecha_obj12_l_model_file.release();
        else
            g_ct_mecha_obj12_s_model_file.release();
    }
    return 1;
}

ModelFileRef g_ct_mecha_obj10_model_file(ASSET_CT_MECHA_OBJ10_BMD);
CollisionFileRef g_ct_mecha_obj10_collision_file(ASSET_CT_MECHA_OBJ10_KCL);
ModelFileRef g_ct_mecha_obj12_s_model_file(ASSET_CT_MECHA_OBJ12S_BMD);
ModelFileRef g_ct_mecha_obj12_l_model_file(ASSET_CT_MECHA_OBJ12L_BMD);
