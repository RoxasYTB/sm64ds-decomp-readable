enum DaObjCtMecha09CAssetId {
    ASSET_CT_MECHA_OBJ09_BMD = 0x05cc,
    ASSET_CT_MECHA_OBJ09_KCL = 0x05cd
};

#pragma defer_codegen off

#include "game/actors/platform/clockwork_moving_beam.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"

#define OBJ_CT_MECHA09_DISTANCE_PARAM_MASK 0xff

#define OBJ_CT_MECHA09_SHADOW_ALPHA 15
#define CLOCK_SETTING_RANDOM 2
#define OBJ_CT_MECHA09_SHADOW_Y FX32_CONST(1)
#define OBJ_CT_MECHA09_RAND_HALF 0x7fff
#define OBJ_CT_MECHA09_LEG_STEPS 6
#define OBJ_CT_MECHA09_LEG_STEP_FRAMES 30
#define OBJ_CT_MECHA09_STOP_FRAMES 5
#define OBJ_CT_MECHA09_DISTANCE_UNSET 0xff

extern CollisionFileRef g_ct_mecha_obj09_collision_file;
extern ModelFileRef g_ct_mecha_obj09_model_file;
extern u8 g_level_entry_band;
s32 s_ttc_elevator_speeds[4] = {
    0x6000,
    0xa000,
    0x6000,
    0x0,
};

extern CLPSBlock s_obj_ct_mecha09_clps;

daObjCtMecha09_c::~daObjCtMecha09_c()
{ }

void daObjCtMecha09_c::update_shadow()
{
    int d = m_pos.y - m_ground_y;
    if (d < 0)
        d = -d;
    if (d > FX32_CONST(2000))
        return;
    matrix4_x3_from_rotation_y(&m_shadow_mat, m_angle.y);
    m_shadow_mat.t.x = m_pos.x >> 3;
    m_shadow_mat.t.y = (m_ground_y + OBJ_CT_MECHA09_SHADOW_Y) >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;
    drop_shadow_scale_xyz(
            m_shadow_model,
            m_shadow_mat,
            FX32_CONST(480),
            FX32_CONST(50),
            FX32_CONST(250),
            OBJ_CT_MECHA09_SHADOW_ALPHA
    );
}

int daObjCtMecha09_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    g_ct_mecha_obj09_model_file.release();
    g_ct_mecha_obj09_collision_file.release();
    return 1;
}

int daObjCtMecha09_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjCtMecha09_c::behavior()
{
    u8 setting = g_level_entry_band;
    m_speed.y = m_direction * s_ttc_elevator_speeds[setting];

    if (setting == CLOCK_SETTING_RANDOM) {
        if (dec_if_above0_short(&m_leg_timer) == 0) {
            u16 rnd = (u32)random_int_internal(&g_actor_rng.value) >> 16;
            if (rnd >= OBJ_CT_MECHA09_RAND_HALF)
                m_direction = 1;
            else
                m_direction = -1;
            m_leg_timer = (rnd % OBJ_CT_MECHA09_LEG_STEPS + 1) * OBJ_CT_MECHA09_LEG_STEP_FRAMES;
            m_leg_length = m_leg_timer;
        } else if (m_leg_timer >= m_leg_length - OBJ_CT_MECHA09_STOP_FRAMES) {
            m_speed.y = 0;
        }
    }

    update_pos(0);

    {
        int y = m_pos.y;
        int lo = m_start_pos_y;
        int hi = m_end_pos_y;
        int in = 0;
        if (y >= lo)
            in = (y <= hi);
        if (in == 0) {
            m_pos.y = (y < lo) ? lo : ((y > hi) ? hi : y);
            m_direction = -m_direction;
        }
    }

    update_model_pos_and_rot_y();
    update_shadow();
    if (is_clsn_in_range(0, 0) != 0)
        update_clsn_pos_and_rot();
    return 1;
}

int daObjCtMecha09_c::init_resources()
{
    BMDFile* bmd;
    KCLFile* kcl;
    FxVec3 pos;

    bmd = dExtSimpleModel_c::load_file(g_ct_mecha_obj09_model_file);
    m_model.set_file(bmd, 1, -1);
    m_shadow_model.init_cuboid();
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    kcl = dBgW_Kc::load_file(g_ct_mecha_obj09_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, s_obj_ct_mecha09_clps);

    m_start_pos_y = m_pos.y;
    {
        int distance = create_param & OBJ_CT_MECHA09_DISTANCE_PARAM_MASK;
        if (distance != OBJ_CT_MECHA09_DISTANCE_UNSET && distance != 0)
            m_end_pos_y = distance * FX32_CONST(10) + m_start_pos_y;
        else
            m_end_pos_y = m_start_pos_y + FX32_CONST(500);
    }
    m_terminal_velocity = -FX32_CONST(60);
    m_speed.y = FX32_CONST(6);
    m_direction = 1;

    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    pos.y -= FX32_CONST(10);
    dBgCh_Gnd ray;
    ray.set_obj_and_pos(pos, 0);
    m_ground_y = pos.y;
    if (ray.detect_clsn())
        m_ground_y = ray.clsn_y;
    return 1;
}

daObjCtMecha09_c* da_obj_ct_mecha09_c_class_init()
{
    return new daObjCtMecha09_c();
}

ModelFileRef g_ct_mecha_obj09_model_file(ASSET_CT_MECHA_OBJ09_BMD);
CollisionFileRef g_ct_mecha_obj09_collision_file(ASSET_CT_MECHA_OBJ09_KCL);

u8 s_ct_mecha09_bss_tail[0xc];
