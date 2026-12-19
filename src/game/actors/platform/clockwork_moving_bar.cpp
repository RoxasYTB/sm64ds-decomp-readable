enum DaObjCtMecha05CAssetId {
    ASSET_CT_MECHA_OBJ05_BMD = 0x05c2,
    ASSET_CT_MECHA_OBJ05_KCL = 0x05c3
};

#include "game/game_common.h"
#include "game/actors/platform/clockwork_moving_bar.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"

#define OBJ_CT_MECHA05_BEHAVIOR_STATE_TIMER_FRAMES 30

#define OBJ_CT_MECHA05_CLSN_SCALE 0x199

#define OBJ_CT_MECHA05_SHADOW_ALPHA 15
#define OBJ_CT_MECHA05_WAIT_RANGE 100
#define OBJ_CT_MECHA05_WAIT_MIN_FRAMES 20
#define OBJ_CT_MECHA05_PULL_BACK_ACCEL 0xbae
#define OBJ_CT_MECHA05_REST_SPEED FX32_CONST(8)
#define OBJ_CT_MECHA05_RETURN_ACCEL 0x6666
#define OBJ_CT_MECHA05_DAMP 0x2599
#define OBJ_CT_MECHA05_RESET_ODDS_MASK 3
#define OBJ_CT_MECHA05_DELAY_MASK 3
#define OBJ_CT_MECHA05_SHADOW_Z (-FX32_CONST(325))

#define STATE_WAIT 0
#define STATE_PULL_BACK 1
#define STATE_SWING 2
#define STATE_RETURN 3

#define CLOCK_SETTING_SLOW 0
#define CLOCK_SETTING_FAST 1
#define CLOCK_SETTING_RANDOM 2
#define CLOCK_SETTING_STOPPED 3

extern ModelFileRef ttc_moving_bar_model_file;
extern CollisionFileRef ttc_moving_bar_clsn_file;

extern u8 g_level_entry_band;
extern const s16 s_ttc_moving_bar_delays[4] = {
    55,
    30,
    55,
    0,
};
s8 s_ttc_moving_bar_random_delays[4] = {
    1,
    12,
    55,
    100,
};
extern CLPSBlock s_obj_ct_mecha05_clps;

daObjCtMecha05_c* da_obj_ct_mecha05_c_class_init();
extern "C" SpawnInfo<daObjCtMecha05_c> g_profile_ct_mecha05 = {
    da_obj_ct_mecha05_c_class_init, 0x0071, 0x00ec, 0x00000002, 0, 0x00600000, 0x01000000, 0x02000000
};

daObjCtMecha05_c* da_obj_ct_mecha05_c_class_init()
{
    return new daObjCtMecha05_c();
}

int daObjCtMecha05_c::init_resources()
{
    BMDFile* model_file = dExtSimpleModel_c::load_file(ttc_moving_bar_model_file);
    m_model.set_file(model_file, 1, -1);
    m_shadow_model.init_cuboid();
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    KCLFile* collision_file = dBgW_Kc::load_file(ttc_moving_bar_clsn_file);
    m_mesh_collider.set_file(
            collision_file, m_clsn_mat, OBJ_CT_MECHA05_CLSN_SCALE, m_angle.y, s_obj_ct_mecha05_clps
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_mesh_collider.set_clip_radius(FX32_CONST(448));
    m_mesh_collider.set_clip_offset_y(FX32_ONE);
    m_prev_angle.y = m_angle.y;
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_state_timer = s_ttc_moving_bar_delays[g_level_entry_band];

    FxVec3 position;
    position.x = m_pos.x;
    position.y = m_pos.y;
    position.z = m_pos.z;
    position.y = position.y - FX32_CONST(10);
    dBgCh_Gnd ground;
    ground.set_obj_and_pos(position, 0);
    m_ground_y = position.y;
    if (ground.detect_clsn())
        m_ground_y = ground.clsn_y;
    return 1;
}

int daObjCtMecha05_c::behavior()
{
    if (g_level_entry_band == CLOCK_SETTING_STOPPED) {
        int ang;
        ang = (u16)m_prev_angle.y;
        m_pos.x = m_home_pos.x + FX_MUL(FX_SinIdx(ang >> 4), FX32_CONST(250));
        ang = (u16)m_prev_angle.y;
        m_pos.z = m_home_pos.z + FX_MUL(FX_CosIdx(ang >> 4), FX32_CONST(250));
        update_model_pos_and_rot_y();
        update_shadow();
        if (is_clsn_in_range(0, 0) != 0)
            update_clsn_pos_and_rot();
        return 1;
    }

    m_prev_travel = m_travel;
    m_travel += m_horz_speed;

    switch (m_state) {
        case STATE_WAIT:
            if (dec_if_above0_short(&m_state_timer) != 0)
                break;
            if (g_level_entry_band == CLOCK_SETTING_RANDOM) {
                int v = (u16)((unsigned)random_int_internal(&g_actor_rng.value) >> 16);
                if (v % 2 == 0) {
                    m_state_timer = v % OBJ_CT_MECHA05_WAIT_RANGE + OBJ_CT_MECHA05_WAIT_MIN_FRAMES;
                }
            }
            m_state++;
            m_horz_speed = -FX32_CONST(8);
            break;

        case STATE_PULL_BACK:
            m_horz_speed += OBJ_CT_MECHA05_PULL_BACK_ACCEL;
            if (m_horz_speed > 0) {
                if (dec_if_above0_short(&m_state_timer) != 0) {
                    m_horz_speed = 0;
                    break;
                }
                m_state++;
                m_horz_speed = FX32_CONST(29);
            }
            break;

        case STATE_SWING: {
            int d = m_travel;
            if (d == FX32_CONST(250)
                || FX_MUL((FX32_CONST(250) - d), (FX32_CONST(250) - m_prev_travel)) < 0) {
                int sp = m_horz_speed;
                if (sp > -OBJ_CT_MECHA05_REST_SPEED && sp < OBJ_CT_MECHA05_REST_SPEED) {
                    m_state++;
                    m_horz_speed = 0;
                    m_state_timer = OBJ_CT_MECHA05_BEHAVIOR_STATE_TIMER_FRAMES;
                    break;
                }
            }
            int m = (m_travel < FX32_CONST(250)) ? OBJ_CT_MECHA05_RETURN_ACCEL : -OBJ_CT_MECHA05_RETURN_ACCEL;
            int sp = m_horz_speed;
            int delta;
            if (FX_MUL(sp, m) >= 0)
                delta = m;
            else
                delta = FX_MUL(m, OBJ_CT_MECHA05_DAMP);
            m_horz_speed += delta;
            if (g_level_entry_band != CLOCK_SETTING_RANDOM)
                break;
            if (FX_MUL(m_travel, m_prev_travel) >= 0)
                break;
            if ((random_int_internal(&g_actor_rng.value) & OBJ_CT_MECHA05_RESET_ODDS_MASK) != 0)
                break;
            reset_to_home();
            break;
        }

        case STATE_RETURN:
            if (dec_if_above0_short(&m_state_timer) != 0)
                break;
            m_horz_speed = -FX32_CONST(5);
            if (m_travel < 0)
                reset_to_home();
            break;
    }

    update_pos(0);
    update_model_pos_and_rot_y();
    update_shadow();
    if (is_clsn_in_range(FX32_CONST(448), FX32_ONE) != 0)
        update_clsn_pos_and_rot();
    return 1;
}

void daObjCtMecha05_c::reset_to_home()
{
    m_state = STATE_WAIT;
    m_travel = 0;
    m_horz_speed = 0;
    m_pos.x = m_home_pos.x;
    m_pos.y = m_home_pos.y;
    m_pos.z = m_home_pos.z;

    u8 setting = g_level_entry_band;
    m_state_timer = s_ttc_moving_bar_delays[setting];
    if (setting != CLOCK_SETTING_RANDOM)
        return;

    m_state_timer = s_ttc_moving_bar_random_delays
            [(u16)((u32)random_int_internal(&g_actor_rng.value) >> 16) & OBJ_CT_MECHA05_DELAY_MASK];
}

int daObjCtMecha05_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjCtMecha05_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    ttc_moving_bar_model_file.release();
    ttc_moving_bar_clsn_file.release();
    return 1;
}

void daObjCtMecha05_c::update_shadow()
{
    int distance = m_pos.y - m_ground_y;
    if (distance < 0)
        distance = -distance;
    if (distance > FX32_CONST(2500) || distance < FX32_CONST(10))
        return;

    FxVec3 offset;
    FxVec3 shadow_pos;
    offset.z = 0;
    offset.z = OBJ_CT_MECHA05_SHADOW_Z;
    shadow_pos.x = 0;
    shadow_pos.y = 0;
    shadow_pos.z = 0;
    offset.x = 0;
    offset.y = 0;

    matrix4_x3_from_rotation_y(&m_shadow_matrix, m_angle.y);
    MTX_MultVec43(&offset, &m_shadow_matrix, &shadow_pos);
    VEC_Add(&shadow_pos, &m_pos, &shadow_pos);

    m_shadow_matrix.t.x = shadow_pos.x >> 3;
    m_shadow_matrix.t.y = m_ground_y >> 3;
    m_shadow_matrix.t.z = shadow_pos.z >> 3;

    drop_shadow_scale_xyz(
            m_shadow_model,
            m_shadow_matrix,
            FX32_CONST(220),
            FX32_CONST(50),
            FX32_CONST(650),
            OBJ_CT_MECHA05_SHADOW_ALPHA
    );
}

ModelFileRef ttc_moving_bar_model_file(ASSET_CT_MECHA_OBJ05_BMD);
CollisionFileRef ttc_moving_bar_clsn_file(ASSET_CT_MECHA_OBJ05_KCL);
