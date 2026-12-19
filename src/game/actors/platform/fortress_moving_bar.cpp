#include "game/actors/platform/fortress_moving_bar.h"
#include "audio/sound_player.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"

#include "engine/file/resource_spec.h"
#include "audio/sound_ids.h"

#define OBJ_BK_DOSSUNBAR_ENTER_WAIT_OUT_STATE_TIMER_FRAMES 20
#define OBJ_BK_DOSSUNBAR_FILES_STRIDE 0xc
#define OBJ_BK_DOSSUNBAR_EASE_DIV 0x800
#define OBJ_BK_DOSSUNBAR_ENTER_EASE_TO_MID_STATE_TIMER_FRAMES 10
#define OBJ_BK_DOSSUNBAR_ENTER_WAIT_MID_STATE_TIMER_FRAMES 5
#define OBJ_BK_DOSSUNBAR_ENTER_EASE_HOME_STATE_TIMER_FRAMES 24
#define OBJ_BK_DOSSUNBAR_ENTER_WAIT_HOME_STATE_TIMER_FRAMES 10

typedef void (daObjBk_Dossunbar_c::*PMF)();
struct StateStep {
    PMF handler;
};

enum {
    MOVING_BAR_BIG_ACTOR_ID = 0x35
};

static inline int is_big_bar(dActor_c* actor)
{
    return actor->actor_id_value == MOVING_BAR_BIG_ACTOR_ID;
}

extern StateStep s_bk_dossunbar_execute_states[7];
extern StateStep s_bk_dossunbar_enter_states[7];

enum DaObjBkDossunbarCState {
    DOSSUNBAR_STATE_WAIT_OUT = 0,
    DOSSUNBAR_STATE_EASE_TO_MID = 1,
    DOSSUNBAR_STATE_WAIT_MID = 2,
    DOSSUNBAR_STATE_EASE_HOME = 3,
    DOSSUNBAR_STATE_COAST_HOME = 4,
    DOSSUNBAR_STATE_WAIT_HOME = 5,
    DOSSUNBAR_STATE_TRAVEL_OUT = 6,
};
extern StateStep s_bk_dossunbar_execute_wait_out_pmf;
extern StateStep s_bk_dossunbar_execute_ease_to_mid_pmf;
extern StateStep s_bk_dossunbar_execute_wait_mid_pmf;
extern StateStep s_bk_dossunbar_execute_ease_home_pmf;
extern StateStep s_bk_dossunbar_execute_coast_home_pmf;
extern StateStep s_bk_dossunbar_execute_wait_home_pmf;
extern StateStep s_bk_dossunbar_execute_travel_out_pmf;
extern StateStep s_bk_dossunbar_enter_wait_out_pmf;
extern StateStep s_bk_dossunbar_enter_ease_to_mid_pmf;
extern StateStep s_bk_dossunbar_enter_wait_mid_pmf;
extern StateStep s_bk_dossunbar_enter_ease_home_pmf;
extern StateStep s_bk_dossunbar_enter_coast_home_pmf;
extern StateStep s_bk_dossunbar_enter_wait_home_pmf;
extern StateStep s_bk_dossunbar_enter_travel_out_pmf;

extern SharedFileRef* s_bk_dossunbar_files[6];

extern "C" {
void approach_asymptotic(int* p, int target, int scale, int max);
int approach_asymptotic_min_step(int* p, int target, int scale, int max, int extra);
}

daObjBk_Dossunbar_c* da_obj_bk_dossunbar_c_class_init_bk_dossunbar_s()
{
    return new daObjBk_Dossunbar_c();
}

daObjBk_Dossunbar_c* da_obj_bk_dossunbar_c_class_init_bk_dossunbar_l()
{
    return new daObjBk_Dossunbar_c();
}

s32 daObjBk_Dossunbar_c::init_resources()
{
    if (is_big_bar(this))
        m_variant = 1;
    else
        m_variant = 0;

    int j0 = m_variant * OBJ_BK_DOSSUNBAR_FILES_STRIDE;
    void* model_file = dExtSimpleModel_c::load_file(**(SharedFileRef**)((char*)&s_bk_dossunbar_files + j0));
    m_model.set_file((BMDFile*)model_file, 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    int j = m_variant * OBJ_BK_DOSSUNBAR_FILES_STRIDE;
    KCLFile* kcl_file = dBgW_Kc::load_file(**(SharedFileRef**)((char*)&s_bk_dossunbar_files[1] + j));
    (&m_mesh_collider)
            ->dBgW_KcMbg::set_file(
                    (kcl_file),
                    *(&m_clsn_mat),
                    FX32_CONST(1.0),
                    m_angle.y,
                    *(CLPSBlock*)(*(void**)((char*)&s_bk_dossunbar_files[2] + j))
            );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_velocity);

    FxVec3 depth_dir;
    depth_dir.x = FX32_ONE;
    depth_dir.y = 0;
    depth_dir.z = 0;
    m_mesh_collider.set_depth_by_dir();
    m_mesh_collider.set_depth_dir(&depth_dir);
    m_mesh_collider.set_depth_dir_min_dot(FX32_CONST(0.8));

    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    change_state(DOSSUNBAR_STATE_WAIT_HOME);
    return 1;
}

s32 daObjBk_Dossunbar_c::behavior()
{
    (this->*(s_bk_dossunbar_execute_states[m_state].handler))();
    update_model_pos_and_rot_y();
    if (is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();
    return 1;
}

s32 daObjBk_Dossunbar_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjBk_Dossunbar_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    (*(SharedFileRef**)((char*)&s_bk_dossunbar_files + m_variant * OBJ_BK_DOSSUNBAR_FILES_STRIDE))->release();
    (*(SharedFileRef**)((char*)&s_bk_dossunbar_files[1] + m_variant * OBJ_BK_DOSSUNBAR_FILES_STRIDE))
            ->release();
    return 1;
}

void daObjBk_Dossunbar_c::change_state(int idx)
{
    (this->*(s_bk_dossunbar_enter_states[idx].handler))();
    m_state = idx;
}

void daObjBk_Dossunbar_c::enter_wait_out()
{
    m_state_timer = OBJ_BK_DOSSUNBAR_ENTER_WAIT_OUT_STATE_TIMER_FRAMES;
}

void daObjBk_Dossunbar_c::execute_wait_out()
{
    m_state_timer -= 1;
    if (m_state_timer > 0)
        return;
    change_state(DOSSUNBAR_STATE_EASE_TO_MID);
}

void daObjBk_Dossunbar_c::enter_ease_to_mid()
{
    m_state_timer = OBJ_BK_DOSSUNBAR_ENTER_EASE_TO_MID_STATE_TIMER_FRAMES;
    Audio::play_bank3(NCS_SE_SCT_OSHIDASHI, m_cam_space_pos);
}

void daObjBk_Dossunbar_c::execute_ease_to_mid()
{
    approach_asymptotic(&m_pos.x, m_home_pos.x - FX32_CONST(360), OBJ_BK_DOSSUNBAR_EASE_DIV, FX32_CONST(70));
    m_state_timer -= 1;
    if (m_state_timer > 0)
        return;
    m_pos.x = m_home_pos.x - FX32_CONST(360);
    change_state(DOSSUNBAR_STATE_WAIT_MID);
}

void daObjBk_Dossunbar_c::enter_wait_mid()
{
    m_state_timer = OBJ_BK_DOSSUNBAR_ENTER_WAIT_MID_STATE_TIMER_FRAMES;
}

void daObjBk_Dossunbar_c::execute_wait_mid()
{
    m_state_timer -= 1;
    if (m_state_timer > 0)
        return;
    if (m_variant == 0)
        change_state(DOSSUNBAR_STATE_EASE_HOME);
    else
        change_state(DOSSUNBAR_STATE_COAST_HOME);
}

void daObjBk_Dossunbar_c::enter_ease_home()
{
    m_state_timer = OBJ_BK_DOSSUNBAR_ENTER_EASE_HOME_STATE_TIMER_FRAMES;
    Audio::play_bank3(NCS_SE_SCT_OSHIDASHI, m_cam_space_pos);
}

void daObjBk_Dossunbar_c::execute_ease_home()
{
    approach_asymptotic_min_step(&m_pos.x, m_home_pos.x, FX32_CONST(0.5), FX32_CONST(180), FX32_CONST(40));
    m_state_timer -= 1;
    if (m_state_timer > 0)
        return;
    m_pos.x = m_home_pos.x;
    change_state(DOSSUNBAR_STATE_WAIT_HOME);
}

void daObjBk_Dossunbar_c::enter_coast_home()
{
    m_speed.x = FX32_CONST(15);
    Audio::play_bank3(NCS_SE_SCT_OSHIDASHI, m_cam_space_pos);
}

void daObjBk_Dossunbar_c::execute_coast_home()
{
    update_pos_with_only_speed(0);
    if (m_pos.x < m_home_pos.x)
        return;
    m_pos.x = m_home_pos.x;
    change_state(DOSSUNBAR_STATE_WAIT_HOME);
}

void daObjBk_Dossunbar_c::enter_wait_home()
{
    m_state_timer = OBJ_BK_DOSSUNBAR_ENTER_WAIT_HOME_STATE_TIMER_FRAMES;
}

void daObjBk_Dossunbar_c::execute_wait_home()
{
    m_state_timer -= 1;
    if (m_state_timer > 0)
        return;
    change_state(DOSSUNBAR_STATE_TRAVEL_OUT);
}

void daObjBk_Dossunbar_c::enter_travel_out()
{
    m_speed.x = -FX32_CONST(20);
    Audio::play_bank3(NCS_SE_SCT_OSHIDASHI, m_cam_space_pos);
}

void daObjBk_Dossunbar_c::execute_travel_out()
{
    update_pos_with_only_speed(0);
    int v = m_home_pos.x - FX32_CONST(490);
    if (m_pos.x > v)
        return;
    m_pos.x = v;
    change_state(DOSSUNBAR_STATE_WAIT_OUT);
}

void daObjBk_Dossunbar_c::on_hit_by_mega_char(daPly_c& player)
{
    player.inc_mega_kill_count();
    kill();
}

void daObjBk_Dossunbar_c::kill()
{
    FxVec3 pos;
    FxVec3 dust_pos;
    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    pos.y += FX32_CONST(200);
    ParticleFx::EffectSystem::new_simple(PTCL_DOSSUNBAR_BREAK, pos.x, pos.y, pos.z);
    dust_pos.x = pos.x;
    dust_pos.y = pos.y;
    dust_pos.z = pos.z;
    poof_dust_at(dust_pos);
    Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);
    mark_for_destruction();
}

enum DaObjBkDossunbarCAssetId {
    ASSET_BK_DOSSUNBAR_L_BMD = 0x058b,
    ASSET_BK_DOSSUNBAR_L_KCL = 0x058c,
    ASSET_BK_DOSSUNBAR_S_BMD = 0x058d,
    ASSET_BK_DOSSUNBAR_S_KCL = 0x058e
};

ModelFileRef g_bk_dossunbar_s_model_file(ASSET_BK_DOSSUNBAR_S_BMD);
CollisionFileRef g_bk_dossunbar_s_collision_file(ASSET_BK_DOSSUNBAR_S_KCL);
ModelFileRef g_bk_dossunbar_l_model_file(ASSET_BK_DOSSUNBAR_L_BMD);
CollisionFileRef g_bk_dossunbar_l_collision_file(ASSET_BK_DOSSUNBAR_L_KCL);
extern struct CLPSBlock s_obj_bk_dossunbar_clps0;
extern struct CLPSBlock s_obj_bk_dossunbar_clps1;

SharedFileRef* s_bk_dossunbar_files[6] = {
    &g_bk_dossunbar_s_model_file, &g_bk_dossunbar_s_collision_file, (SharedFileRef*)&s_obj_bk_dossunbar_clps0,
    &g_bk_dossunbar_l_model_file, &g_bk_dossunbar_l_collision_file, (SharedFileRef*)&s_obj_bk_dossunbar_clps1,
};

StateStep s_bk_dossunbar_enter_states[7] = {
    s_bk_dossunbar_enter_wait_out_pmf,   s_bk_dossunbar_enter_ease_to_mid_pmf,
    s_bk_dossunbar_enter_wait_mid_pmf,   s_bk_dossunbar_enter_ease_home_pmf,
    s_bk_dossunbar_enter_coast_home_pmf, s_bk_dossunbar_enter_wait_home_pmf,
    s_bk_dossunbar_enter_travel_out_pmf,
};
StateStep s_bk_dossunbar_execute_states[7] = {
    s_bk_dossunbar_execute_wait_out_pmf,   s_bk_dossunbar_execute_ease_to_mid_pmf,
    s_bk_dossunbar_execute_wait_mid_pmf,   s_bk_dossunbar_execute_ease_home_pmf,
    s_bk_dossunbar_execute_coast_home_pmf, s_bk_dossunbar_execute_wait_home_pmf,
    s_bk_dossunbar_execute_travel_out_pmf,
};
