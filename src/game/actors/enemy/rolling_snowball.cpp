#pragma defer_codegen off

#include "game/game_decls.h"
#include "game/actors/enemy/rolling_snowball.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define SNOWBALL_INIT_STATE0_STATE_TIMER_FRAMES 200

#define SNOWBALL_POS_SHIFT 3

extern ModelFileRef g_snow_ball_model_file;
extern DaSnowballStateRec s_snowball_state;

void play_bank3_sound_at_position(unsigned int a0, const FxVec3* a1);

daSnowball_c::~daSnowball_c()
{ }

enum SnowballBool {
    SNOWBALL_FALSE,
    SNOWBALL_TRUE
};

enum {
    ACTOR_ID_PLAYER = 191
};

enum {
    PTCL_SNOWBALL_BURST = 0x11c
};

enum {
    SND3_SNOWBALL_BURST = 0x3c
};

enum {
    SNOWBALL_CC_FLAGS = 0x200004,
    SNOWBALL_CC_VULN = 0x40010
};

enum {
    snowball_hit_bit_0x_10 = 0x10,
    snowball_hit_bit_0x_40000 = 0x40000
};

void daSnowball_c::handle_contact()
{
    dActor_c* other;
    int flags;
    unsigned int id = md_cc_ac_c.other_owner;
    if (id == 0)
        return;
    other = dActor_c::find_with_id(id);
    if (other == 0)
        return;
    flags = md_cc_ac_c.hit_flags;
    if ((flags & snowball_hit_bit_0x_10) || (flags & snowball_hit_bit_0x_40000)) {
        ParticleFx::EffectSystem::new_simple(PTCL_SNOWBALL_BURST, m_pos.x, m_pos.y, m_pos.z);
        mark_for_destruction();
        return;
    }
    {
        SnowballBool eq = (SnowballBool)(other->actor_id_value == ACTOR_ID_PLAYER);
        if (eq != SNOWBALL_FALSE) {
            daPly_c* player = static_cast<daPly_c*>(other);
            if (player->m_is_vanish != 0)
                return;
            if (player->m_is_metal == 1) {
                ParticleFx::EffectSystem::new_simple(PTCL_SNOWBALL_BURST, m_pos.x, m_pos.y, m_pos.z);
                mark_for_destruction();
                return;
            }
            {
                FxVec3 pos;
                pos.x = m_pos.x;
                pos.y = m_pos.y;
                pos.z = m_pos.z;
                player->hurt(pos, 1, FX32_CONST(12), 1, 0, 1);
                play_bank3_sound_at_position(SND3_SNOWBALL_BURST, &m_cam_space_pos);
                ParticleFx::EffectSystem::new_simple(PTCL_SNOWBALL_BURST, m_pos.x, m_pos.y, m_pos.z);
                mark_for_destruction();
                return;
            }
        }
    }
}

int daSnowball_c::state0()
{
    if (this->m_reached_spawn_y == 0 && this->m_terminal_velocity == -FX32_CONST(60)) {
        if (this->m_spawn_pos.y > this->m_pos.y) {
            this->m_speed.y = 0;
            this->m_vert_accel = 0;
            this->m_reached_spawn_y = 1;
        }
    }
    if (this->m_state_timer == 0 || m_with_mesh_clsn.is_on_ground() != 0) {
        play_bank3_sound_at_position(SND3_SNOWBALL_BURST, &this->m_cam_space_pos);
        ParticleFx::EffectSystem::new_simple(PTCL_SNOWBALL_BURST, this->m_pos.x, this->m_pos.y, this->m_pos.z);
        mark_for_destruction();
    }
    if (this->m_speed.x != 0 || this->m_speed.z != 0) {
        handle_contact();
    }
    return 1;
}

int daSnowball_c::init_state0()
{
    this->m_reached_spawn_y = 0;
    this->m_state_timer = SNOWBALL_INIT_STATE0_STATE_TIMER_FRAMES;
    return 1;
}

int daSnowball_c::set_state(DaSnowballStateRec* p)
{
    m_state_rec = p;
    DaSnowballStateRec* q = m_state_rec;
    if (q->enter == 0)
        return 1;
    return (this->*(q->enter))();
}

void daSnowball_c::update_model_matrix()
{
    FxVec3 v;
    vec3_asr(&v, &m_pos, SNOWBALL_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3 = g_scratch_mtx;
}

int daSnowball_c::cleanup_resources()
{
    g_snow_ball_model_file.release();
    return 1;
}

void daSnowball_c::on_pending_destroy()
{ }

int daSnowball_c::render()
{
    m_model.render(0);
    return 1;
}

int daSnowball_c::behavior()
{
    dec_if_above0_short(&m_state_timer);
    DaSnowballStateRec* rec = m_state_rec;
    if (rec->update != 0)
        (this->*(rec->update))();
    int v = m_speed.y + m_vert_accel;
    int hi = m_terminal_velocity;
    if (v >= hi)
        hi = v;
    int speed_z = m_speed.z;
    m_speed.y = hi;
    m_speed.z = speed_z;
    update_pos_with_only_speed(&md_cc_ac_c);
    update_wm_clsn(m_with_mesh_clsn, 0);
    m_angle.y = m_prev_angle.y;
    update_model_matrix();
    md_cc_ac_c.clear();
    daPly_c* player = closest_player();
    if (player != 0 && player->m_is_vanish == 0)
        md_cc_ac_c.refresh_frame();
    return 1;
}

int daSnowball_c::init_resources()
{
    BMDFile* file = dExtSimpleModel_c::load_file(g_snow_ball_model_file);
    if (m_model.set_file(file, 1, -1) == 0)
        return 0;

    m_shadow_model.init_cylinder();

    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    md_cc_ac_c.init(this, FX32_CONST(30), FX32_CONST(30), SNOWBALL_CC_FLAGS, SNOWBALL_CC_VULN);

    m_spawn_pos.x = m_pos.x;
    m_spawn_pos.y = m_pos.y;
    m_spawn_pos.z = m_pos.z;
    m_pos.y += FX32_CONST(50);
    m_angle.y = m_prev_angle.y;
    m_with_mesh_clsn.init(this, FX32_CONST(20), FX32_CONST(20), 0, 0);

    set_state(&s_snowball_state);
    return 1;
}

daSnowball_c* da_snowball_c_class_init()
{
    return new daSnowball_c();
}

DaSnowballStateRec s_snowball_state = {
    &daSnowball_c::init_state0,
    &daSnowball_c::state0,
};
