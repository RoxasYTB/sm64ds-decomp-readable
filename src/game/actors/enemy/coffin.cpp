enum DaObjCasketCAssetId {
    ASSET_CASKET_BMD = 0x05b4,
    ASSET_CASKET_KCL = 0x05b5
};

#include "game/actors/enemy/coffin.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "game/player/player_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_CASKET_ST_WAIT_INIT_STATE_TIMER_FRAMES 60
#define OBJ_CASKET_ST_STAND_UP_INIT_STATE_TIMER_FRAMES 60
#define OBJ_CASKET_ST_STAND_UP_MAIN_STATE_TIMER_FRAMES_LIMIT 30

#define OBJ_CASKET_CLSN_SCALE 0x199
#define OBJ_CASKET_KIND_PARAM_MASK 0xff
#define OBJ_CASKET_FIXED_SETTING 1
#define OBJ_CASKET_ANG_ACCEL 0xc8
#define OBJ_CASKET_FALL_ANG_SPEED 0x7d0
#define OBJ_CASKET_RISE_ANG_SPEED 0x3e8
#define OBJ_CASKET_SHAKE 0xc8

typedef void (daObjCasket_c::*state_func)();

struct CasketState {
    state_func m_init_slot;
    state_func exec;
    const char* name;
};

extern state_func s_wait_init_pmf;
extern state_func s_stand_up_main_pmf;
extern state_func s_stand_up_init_pmf;
extern state_func s_wait_main_pmf;
extern char s_casket_wait_name[];
extern char s_casket_stand_up_name[];
extern CasketState s_casket_states[];

enum DaObjCasketCState {
    CASKET_STATE_WAIT = 0,
    CASKET_STATE_STAND_UP = 1,
};
extern ModelFileRef g_casket_model_file;
extern CollisionFileRef g_casket_collision_file;
extern CLPSBlock s_casket_clps_block;

daObjCasket_c* da_obj_casket_c_class_init()
{
    return new daObjCasket_c();
}

int daObjCasket_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_casket_model_file), 1, -1);
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);

    FxVec3 local_offset;
    FxVec3 world_offset;
    local_offset.x = 0;
    local_offset.y = 0;
    local_offset.z = FX32_CONST(200);
    world_offset.x = 0;
    world_offset.y = 0;
    world_offset.z = 0;
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    MTX_MultVec43(&local_offset, &g_scratch_mtx, &world_offset);
    FxVec3 new_pos;
    vec3_add(&new_pos, &m_pos, &world_offset);
    m_pos.x = new_pos.x;
    m_pos.y = new_pos.y;
    m_pos.z = new_pos.z;

    update_model_transform();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(g_casket_collision_file),
            m_clsn_mat,
            OBJ_CASKET_CLSN_SCALE,
            m_angle.y,
            s_casket_clps_block
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    return 1;
}

int daObjCasket_c::behavior()
{
    if ((param1 & OBJ_CASKET_KIND_PARAM_MASK) == OBJ_CASKET_FIXED_SETTING) {
        update_model_transform();
        if (is_clsn_in_range(0, 0))
            update_clsn_pos_and_rot();
        return 1;
    }

    m_behavior_timer++;
    run_state();
    update_model_transform();
    if (is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();
    return 1;
}

int daObjCasket_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjCasket_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    g_casket_model_file.release();
    g_casket_collision_file.release();
    return 1;
}

void daObjCasket_c::run_state()
{
    (this->*s_casket_states[m_state].exec)();
}

void daObjCasket_c::set_state(int state)
{
    m_state = state;
    (this->*s_casket_states[m_state].m_init_slot)();
}

void daObjCasket_c::st_wait_init()
{
    m_angle_step = 0;
    m_state_timer = OBJ_CASKET_ST_WAIT_INIT_STATE_TIMER_FRAMES;
}

void daObjCasket_c::st_wait_main()
{
    FxVec3 land_local, land_world;
    FxVec3 player_pos;
    FxVec3 reach_local, reach_world;
    FxVec3 quake_pos;
    FxVec3 dust_pos;

    if (m_angle.x != 0) {
        approach_linear(m_angle_step, -OBJ_CASKET_FALL_ANG_SPEED, OBJ_CASKET_ANG_ACCEL);
        if (approach_linear(m_angle.x, 0, -m_angle_step) == 0)
            return;
        quake_pos.x = m_pos.x;
        quake_pos.y = m_pos.y;
        quake_pos.z = m_pos.z;
        earthquake(quake_pos, FX32_CONST(1500));

        land_local.x = 0;
        land_local.y = 0;
        land_local.z = -FX32_CONST(200);
        land_world.x = 0;
        land_world.y = 0;
        land_world.z = 0;
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
        MTX_MultVec43(&land_local, &g_scratch_mtx, &land_world);
        VEC_Add(&land_world, &m_pos, &land_world);
        dust_pos.x = land_world.x;
        dust_pos.y = land_world.y;
        dust_pos.z = land_world.z;
        landing_dust_at(dust_pos, true);
        Audio::play_bank3(NCS_SE_SCT_COFFIN_FALL, m_cam_space_pos);
    } else {
        FxVec3* player_pos_ptr;
        daPly_c* closest = closest_player();
        if (closest == 0)
            return;
        player_pos_ptr = &closest->m_pos;
        player_pos.x = player_pos_ptr->x;
        player_pos.y = player_pos_ptr->y;
        player_pos.z = player_pos_ptr->z;
        reach_local.x = 0;
        reach_local.y = FX32_CONST(100);
        reach_local.z = -FX32_CONST(200);
        reach_world.x = 0;
        reach_world.y = 0;
        reach_world.z = 0;
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
        MTX_MultVec43(&reach_local, &g_scratch_mtx, &reach_world);
        VEC_Add(&reach_world, &m_pos, &reach_world);
        if (vec3_horz_dist(&reach_world, &player_pos) >= FX32_CONST(300))
            return;
        if (dec_if_above0_short(&m_state_timer) != 0)
            return;
        set_state(CASKET_STATE_STAND_UP);
    }
}

void daObjCasket_c::st_stand_up_init()
{
    m_angle_step = 0;
    m_state_timer = OBJ_CASKET_ST_STAND_UP_INIT_STATE_TIMER_FRAMES;
    Audio::play_bank3(NCS_SE_SCT_COFFIN_UP, m_cam_space_pos);
}

void daObjCasket_c::st_stand_up_main()
{
    if (m_angle.x != DEG(90)) {
        approach_linear(m_angle_step, OBJ_CASKET_RISE_ANG_SPEED, OBJ_CASKET_ANG_ACCEL);
        approach_linear(m_angle.x, DEG(90), m_angle_step);
        return;
    }
    dec_if_above0_short(&m_state_timer);
    if (m_state_timer == 0) {
        set_state(CASKET_STATE_WAIT);
        m_angle.z = 0;
        return;
    }
    if (m_state_timer > OBJ_CASKET_ST_STAND_UP_MAIN_STATE_TIMER_FRAMES_LIMIT)
        return;
    if (m_behavior_timer % 4 == 0)
        Audio::play_bank3(NCS_SE_SCT_COFFIN_DOWN, m_cam_space_pos);
    m_angle.z = (m_behavior_timer & 1) * (OBJ_CASKET_SHAKE * 2) - OBJ_CASKET_SHAKE;
}

void daObjCasket_c::update_model_transform()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

ModelFileRef g_casket_model_file(ASSET_CASKET_BMD);
CollisionFileRef g_casket_collision_file(ASSET_CASKET_KCL);

char s_casket_wait_name[8] = "WAIT";
char s_casket_stand_up_name[8] = "STANDUP";

CasketState s_casket_states[] = {
    { s_wait_init_pmf, s_wait_main_pmf, s_casket_wait_name },
    { s_stand_up_init_pmf, s_stand_up_main_pmf, s_casket_stand_up_name },
};
