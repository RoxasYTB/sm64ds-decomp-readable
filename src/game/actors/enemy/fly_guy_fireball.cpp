#pragma defer_codegen off

#include "game/actors/enemy/fly_guy_fireball.h"
#include "audio/sound_ids.h"
#include "base_types.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define PROPELLER_HEYHO_FIRE_INIT_STATE0_STATE_TIMER_FRAMES 200

#define PROPELLER_HEYHO_FIRE_FIRE_VARIANT_PARAM_MASK 0xff

#define PROPELLER_HEYHO_FIRE_POS_SHIFT 3

#define ACTOR_PLAYER 191

struct BMDFile;

extern ModelFileRef g_yurei_mucho_ball_model_file;

extern daPropeller_Heyho_Fire_c::MachineState s_propeller_heyho_fire_state;

void play_bank3_sound_at_position(unsigned int a, const FxVec3* v);

daPropeller_Heyho_Fire_c::~daPropeller_Heyho_Fire_c()
{ }

void daPropeller_Heyho_Fire_c::check_player_hit()
{
    dActor_c* other_actor;
    daPly_c* player;
    int isPlayer;
    int flags;
    FxVec3 v;

    if (md_cc_ac_c.other_owner == 0) {
        return;
    }
    other_actor = dActor_c::find_with_id(md_cc_ac_c.other_owner);
    if (other_actor == 0) {
        return;
    }
    isPlayer = (other_actor->actor_id_value == ACTOR_PLAYER);
    if (isPlayer == 0) {
        return;
    }
    player = static_cast<daPly_c*>(other_actor);
    if (player->m_is_vanish != 0) {
        return;
    }
    if (player->m_is_metal != 0) {
        m_deflected = 1;
        Audio::Play(NCS_SEQARC_PLAYER, NCS_SE_PT_METAL_REBOUND, m_cam_space_pos);
        m_prev_angle.y -= DEG(180);
        m_speed.x = 0;
        m_speed.y = FX32_CONST(30);
        m_speed.z = 0;
        m_vert_accel = -FX32_CONST(4);
        return;
    }
    flags = md_cc_ac_c.hit_flags;
    small_poof_dust();
    play_bank3_sound_at_position(NCS_SE_SCT_DISAPPEAR, &m_cam_space_pos);
    mark_for_destruction();
    if ((flags & DCC_MEGA_CHARACTER) != 0) {
        return;
    }
    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    player->hurt(v, 1, FX32_CONST(12), 1, 0, 1);
}

int daPropeller_Heyho_Fire_c::state0()
{
    if (m_state_timer == 0 || m_with_mesh_clsn.is_on_ground() || m_with_mesh_clsn.is_on_wall()) {
        small_poof_dust();
        play_bank3_sound_at_position(NCS_SE_SCT_DISAPPEAR, &m_cam_space_pos);
        mark_for_destruction();
        return 1;
    }
    if (m_deflected == 0)
        check_player_hit();
    return 1;
}

int daPropeller_Heyho_Fire_c::init_state0()
{
    m_state_timer = PROPELLER_HEYHO_FIRE_INIT_STATE0_STATE_TIMER_FRAMES;
    return 1;
}

int daPropeller_Heyho_Fire_c::set_state(MachineState* state)
{
    m_current_state = state;
    MachineState* s = m_current_state;
    if (s->m_init == 0)
        return 1;
    return (this->*(s->m_init))();
}

void daPropeller_Heyho_Fire_c::update_model_matrix()
{
    FxVec3 v;
    vec3_asr(&v, &m_pos, PROPELLER_HEYHO_FIRE_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3 = g_scratch_mtx;
}

int daPropeller_Heyho_Fire_c::cleanup_resources()
{
    g_yurei_mucho_ball_model_file.release();
    return 1;
}

void daPropeller_Heyho_Fire_c::on_pending_destroy()
{ }

int daPropeller_Heyho_Fire_c::render()
{
    m_model.render(0);
    return 1;
}

int daPropeller_Heyho_Fire_c::behavior()
{
    dec_if_above0_short(&m_state_timer);
    MachineState* h = m_current_state;
    if (h->m_main != 0) {
        (this->*(h->m_main))();
    }
    {
        int speed = m_speed.y;
        int accel = m_vert_accel;
        int limit = m_terminal_velocity;
        int keep = m_speed.z;
        int next = speed + accel;
        if (next >= limit)
            limit = next;
        m_speed.y = limit;
        m_speed.z = keep;
        update_pos_with_only_speed(&md_cc_ac_c);
    }
    update_wm_clsn(m_with_mesh_clsn, 0);
    m_angle.y = m_prev_angle.y;
    update_model_matrix();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daPropeller_Heyho_Fire_c::init_resources()
{
    BMDFile* file = dExtSimpleModel_c::load_file(g_yurei_mucho_ball_model_file);
    if (m_model.set_file(file, 1, -1) == 0)
        return 0;
    m_fire_variant = create_param & PROPELLER_HEYHO_FIRE_FIRE_VARIANT_PARAM_MASK;
    if (m_fire_variant > 1)
        m_fire_variant = 0;
    m_terminal_velocity = -FX32_CONST(100);
    md_cc_ac_c.init(this, FX32_CONST(10), FX32_CONST(10), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    m_angle.y = m_prev_angle.y;
    m_with_mesh_clsn.init(this, FX32_CONST(10), FX32_CONST(10), 0, 0);
    set_state(&s_propeller_heyho_fire_state);
    return 1;
}

daPropeller_Heyho_Fire_c* da_propeller_heyho_fire_c_class_init(void)
{
    return new daPropeller_Heyho_Fire_c;
}

daPropeller_Heyho_Fire_c::MachineState s_propeller_heyho_fire_state = {
    &daPropeller_Heyho_Fire_c::init_state0,
    &daPropeller_Heyho_Fire_c::state0,
};
