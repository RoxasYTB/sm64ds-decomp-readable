#include "game/game_common.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actors/item/koopa_shell.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"

#define SHL_INIT_RESOURCES_STATE_TIMER_FRAMES 20
#define SHL_ST_RIDDEN_INIT_DESPAWN_TIMER_FRAMES 100

#define SHL_VULN_FLAGS (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_YOSHI_TONGUE | DCC_ENEMY | DCC_PLAYER_INTERACT)

#define SHL_SHADOW_ALPHA 15
#define SHL_DEATH_FLAGS_COIN_AND_TRACK 3
#define SHL_BLINK_FRAMES 45
#define SHL_RIDE_BLOCK_FLAGS 0x26fe0
#define SHL_SLIP_SOUND_ICE_TYPE 7

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191

typedef int (daShl_c::*shl_state_fn)();
struct ShlState {
    shl_state_fn enter;
    shl_state_fn tick;
};
struct ShlStateEnd {
    ShlState rec;
    shl_state_fn tail[3];
};

extern "C" {
extern ShlState s_shell_ridden_state;
extern ShlState s_shell_held_state;
extern ShlState s_shell_idle_state;
extern ShlStateEnd s_shell_sliding_state;
extern ModelFileRef g_shell_green_model_file;
extern ModelFileRef g_shell_red_model_file;
extern SharedFileRef* const s_shl_model_files[2] = {
    &g_shell_green_model_file,
    &g_shell_red_model_file,
};
}

int surface_info_test_flag0_x20(int* si);

daShl_c* da_shl_c_class_init()
{
    return new daShl_c();
}

s32 daShl_c::on_yoshi_try_eat()
{
    return m_model_index == 0 ? YOSHI_EAT_HOLD : YOSHI_EAT_FIRE;
}

s32 daShl_c::init_resources()
{
    m_model_index = param1 & 1;
    m_variant = (param1 >> 4) & 1;
    BMDFile* bmd = dExtSimpleModel_c::load_file(*s_shl_model_files[m_model_index]);
    if (m_model.set_file(bmd, 1, 1) == 0)
        return 0;
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    md_cc_c.init(this, FX32_CONST(60), FX32_CONST(70), DCC_CHAR_PROJECTILE | DCC_COLLECTABLE, SHL_VULN_FLAGS);
    m_spawn_pos.x = m_pos.x;
    m_spawn_pos.y = m_pos.y;
    m_spawn_pos.z = m_pos.z;
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(50);
    m_state_timer = SHL_INIT_RESOURCES_STATE_TIMER_FRAMES;
    m_carrier = 0;
    m_mesh_clsn.init(this, FX32_CONST(40), FX32_CONST(40), 0, 0);
    m_mesh_clsn.start_detecting_water();
    set_state(&s_shell_idle_state);
    m_ride_trail_particle = 0;
    m_ride_water_b_particle = m_ride_trail_particle;
    m_ride_water_a_particle = m_ride_water_b_particle;
    m_ride_lava_particle = m_ride_water_a_particle;
    return 1;
}

s32 daShl_c::behavior()
{
    if (this->update_kill_by_wall_or_ground(&m_mesh_clsn, &m_model, SHL_DEATH_FLAGS_COIN_AND_TRACK) != 0)
        return 1;

    if (update_yoshi_eat(m_mesh_clsn) != 0) {
        if (m_eaten_by_yoshi != 0) {
            m_spawn_angle_y = m_prev_angle.y;
            set_state(&s_shell_sliding_state.rec);
            m_flags &= ~ACTOR_FLAG_SPAT_OUT;
            m_eaten_by_yoshi = 0;
        }
        update_model_and_shadow();
        md_cc_c.clear();
        return 1;
    }

    if (m_despawn_timer != 0 && m_state == &s_shell_idle_state) {
        if (dec_if_above0_byte(&m_despawn_timer) == 0) {
            mark_for_destruction();
            return 1;
        }
    } else {
        m_despawn_timer = 0;
    }

    dec_if_above0_short(&m_state_timer);

    {
        ShlState* state_value = m_state;
        int res;
        if (state_value->tick == 0)
            res = 1;
        else
            res = (this->*state_value->tick)();
        if (res == 0)
            return 1;
    }

    handle_player_touch();

    if (m_vert_accel != 0) {
        update_pos(&md_cc_c);
        update_wm_clsn(m_mesh_clsn, 0);
        if (m_mesh_clsn.is_on_ground() != 0 || m_mesh_clsn.is_on_wall() != 0) {
            if (m_mesh_clsn.is_on_wall() != 0) {
                if (m_state == &s_shell_sliding_state.rec) {
                    poof_dust();
                    mark_for_destruction();
                    return 0;
                }
            }
            if (m_mesh_clsn.is_on_ground() != 0) {
                if (m_state == &s_shell_idle_state) {
                    m_vert_accel = 0;
                    m_speed.y = 0;
                }
                if (m_state != &s_shell_ridden_state && m_state != &s_shell_held_state)
                    vanish_on_water();
            }
        }
    }

    if (m_model_index == 0)
        update_ride_trail();
    update_model_and_shadow();
    md_cc_c.clear();
    if (m_state != &s_shell_ridden_state)
        md_cc_c.refresh_frame();
    return 1;
}

s32 daShl_c::render()
{
    int b = (m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (b != 0)
        return 1;
    {
        unsigned char v = m_despawn_timer;
        if (v < SHL_BLINK_FRAMES) {
            if (v & 1)
                return 1;
        }
    }
    m_model.render(0);
    return 1;
}

void daShl_c::on_pending_destroy()
{ }

s32 daShl_c::cleanup_resources()
{
    s_shl_model_files[m_model_index]->release();
    return 1;
}

int daShl_c::set_state(ShlState* state)
{
    m_state = state;
    ShlState* state_value = m_state;
    if (state_value->enter == 0)
        return 1;
    return (this->*state_value->enter)();
}

int daShl_c::st_idle_init()
{
    m_horz_speed = 0;

    if (m_variant != 0) {
        m_flags |= ACTOR_FLAG_GRABBABLE;
        md_cc_c.vuln_flags |= DCC_GRAB;
        m_vert_accel = 0;
    }

    return 1;
}

int daShl_c::st_idle_main()
{
    return 1;
}

int daShl_c::st_sliding_init()
{
    m_prev_angle.y = m_spawn_angle_y;
    m_angle.y = m_prev_angle.y;
    m_horz_speed = FX32_CONST(30);
    m_vert_accel = -FX32_CONST(2);
    md_cc_c2.init(this, FX32_CONST(40), FX32_CONST(60), DCC_CHAR_MOVEMENT | DCC_EGG | DCC_COLLECTABLE, 0);
    return 1;
}

int daShl_c::st_sliding_main()
{
    m_angle.y += DEG(22.5);
    md_cc_c2.clear();
    md_cc_c2.refresh_frame();
    return 1;
}

int daShl_c::st_ridden_init()
{
    md_cc_c.init(this, 0, 0, DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, 0);
    m_flags &= ~(MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER);
    m_despawn_timer = SHL_ST_RIDDEN_INIT_DESPAWN_TIMER_FRAMES;
    return 1;
}

int daShl_c::st_ridden_main()
{
    if (m_carrier == 0 || m_carrier->is_on_shell() == 0) {
        poof_dust();
        mark_for_destruction();
        return 0;
    }
    m_pos = m_carrier->m_pos;
    m_angle.y += DEG(22.5);
    return 1;
}

int daShl_c::st_held_init()
{
    md_cc_c.flags |= DCC_CHAR_MOVEMENT;
    md_cc_c.flags &= ~DCC_CHAR_PROJECTILE;
    return 1;
}

int daShl_c::st_held_main()
{
    int b = (m_flags & ACTOR_FLAG_HELD) != 0;
    if (!b) {
        poof_dust();
        mark_for_destruction();
    }
    return 1;
}

int daShl_c::on_jumped_on(dActor_c* player)
{
    if (m_carrier != 0)
        return 0;
    m_carrier = static_cast<daPly_c*>(player);
    if (m_state != &s_shell_ridden_state)
        set_state(&s_shell_ridden_state);
    return 1;
}

int daShl_c::on_kicked(dActor_c* kicker)
{
    if (m_state == &s_shell_sliding_state.rec)
        return 0;
    m_spawn_angle_y = kicker->m_angle.y;
    set_state(&s_shell_sliding_state.rec);
    return 1;
}

void daShl_c::update_model_and_shadow()
{
    int carried_value = (m_flags & ACTOR_FLAG_CARRIED) != 0;
    if (carried_value) {
        FxVec3 offset;
        offset.x = FX32_CONST(30);
        offset.y = -FX32_CONST(30);
        offset.z = FX32_CONST(50);
        m_model.mat4x3 = *update_carry(*m_carrier, offset);
    } else {
        matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
        m_model.mat4x3.t.x = m_pos.x >> 3;
        m_model.mat4x3.t.y = m_pos.y >> 3;
        m_model.mat4x3.t.z = m_pos.z >> 3;
    }
    int hidden = (m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (hidden)
        return;
    drop_shadow_rad_height(m_shadow_model, m_model.mat4x3, FX32_CONST(80), FX32_CONST(80), SHL_SHADOW_ALPHA);
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

void daShl_c::handle_player_touch()
{
    daPly_c* player;
    s32 hit;
    u32 id;
    FxVec3 v1, v2;

    id = md_cc_c.other_owner;
    if (id == 0)
        return;
    player = static_cast<daPly_c*>(dActor_c::find_with_id(id));
    if (!player)
        return;

    {
        if (!is_player_actor(player))
            return;
    }
    if (m_state_timer != 0)
        return;

    hit = md_cc_c.hit_flags;
    if (hit & DCC_MEGA_CHARACTER) {
        Vector316 dir;
        dir.x = FX32_CONST(2);
        dir.y = 0;
        dir.z = 0;
        kill_by_invincible_char(dir, *player, md_cc_c.height >> 1);
        return;
    }

    if (m_variant != 0) {
        if (m_state != &s_shell_idle_state)
            return;
        if (!(hit & DCC_GRAB))
            return;
        if (player->try_grab(*this) == 0)
            return;
        m_carrier = player;
        set_state(&s_shell_held_state);
        return;
    }

    if (m_model_index != 0) {
        s32 attack = hit & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
        if (attack) {
            play_landing_sound(attack);
            on_kicked(player);
            return;
        }
        if (m_state != &s_shell_sliding_state.rec)
            return;
        v1.x = m_pos.x;
        v1.y = m_pos.y;
        v1.z = m_pos.z;
        player->hurt(v1, 1, FX32_CONST(12), 1, 0, 1);
        return;
    }

    if (m_state == &s_shell_sliding_state.rec) {
        v2.x = m_pos.x;
        v2.y = m_pos.y;
        v2.z = m_pos.z;
        player->hurt(v2, 1, FX32_CONST(12), 1, 0, 1);
        return;
    }

    if (m_state != &s_shell_idle_state)
        return;
    if (hit & SHL_RIDE_BLOCK_FLAGS)
        return;
    if ((player)->start_shell_ride(this) != 1)
        return;
    on_jumped_on(player);
}

void daShl_c::update_ride_trail()
{
    FxVec3 trail = m_pos;

    if (m_state == &s_shell_ridden_state && m_carrier != 0 && m_carrier->m_is_airborne == 0) {
        dBgCh_Gnd ground;
        ground.start_detecting_water();
        FxVec3 probe(m_pos.x, m_pos.y + FX32_CONST(50), m_pos.z);
        ground.set_obj_and_pos(probe, this);
        if (ground.detect_clsn()) {
            if (surface_info_test_flag0_x20((int*)&ground.surface)) {
                trail.y = ground.clsn_y + FX32_CONST(60);
                m_ride_trail_particle = 0;
                m_ride_lava_particle = m_ride_trail_particle;
                m_ride_water_a_particle = ParticleFx::EffectSystem::new_check_water_ripple(
                        m_ride_water_a_particle, PTCL_SHELL_RIDE_WATER_A, trail.x, trail.y, trail.z, 0
                );
                m_ride_water_b_particle = ParticleFx::EffectSystem::New(
                        m_ride_water_b_particle, PTCL_SHELL_RIDE_WATER_B, trail.x, trail.y, trail.z, 0, 0
                );
                if (m_sound_id != ground.surface.clps.get_sound_type() + NCS_SE_PL_KOURA_SLIP_NOCODE)
                    m_sound_handle = 0;
                m_sound_id = ground.surface.clps.get_sound_type() + NCS_SE_PL_KOURA_SLIP_NOCODE;
                m_sound_handle = Audio::play_long(m_sound_handle, 0, m_sound_id, m_cam_space_pos, 0);
                return;
            }
            if (ground.surface.clps.get_surface_type() == SURFACE_TYPE_LAVA) {
                if (ground.surface.clps.get_sound_type() == SHL_SLIP_SOUND_ICE_TYPE) {
                    trail.y = ground.clsn_y + FX32_CONST(60);
                    m_ride_trail_particle = 0;
                    m_ride_lava_particle = m_ride_trail_particle;
                    m_ride_water_a_particle = ParticleFx::EffectSystem::new_check_water_ripple(
                            m_ride_water_a_particle, PTCL_SHELL_RIDE_WATER_A, trail.x, trail.y, trail.z, 0
                    );
                    m_ride_water_b_particle = ParticleFx::EffectSystem::New(
                            m_ride_water_b_particle, PTCL_SHELL_RIDE_WATER_B, trail.x, trail.y, trail.z, 0, 0
                    );
                    if (m_sound_id != ground.surface.clps.get_sound_type() + NCS_SE_PL_KOURA_SLIP_NOCODE)
                        m_sound_handle = 0;
                    m_sound_id = ground.surface.clps.get_sound_type() + NCS_SE_PL_KOURA_SLIP_NOCODE;
                    m_sound_handle = Audio::play_long(m_sound_handle, 0, m_sound_id, m_cam_space_pos, 0);
                } else {
                    trail.y = ground.clsn_y + FX32_CONST(10);
                    m_ride_water_b_particle = 0;
                    m_ride_water_a_particle = m_ride_water_b_particle;
                    m_ride_trail_particle = m_ride_water_a_particle;
                    m_ride_lava_particle = ParticleFx::EffectSystem::New(
                            m_ride_lava_particle, PTCL_SHELL_RIDE_LAVA, trail.x, trail.y, trail.z, 0, 0
                    );
                    if (m_sound_id != NCS_SE_PL_KOURA_SLIP_MAGMA)
                        m_sound_handle = 0;
                    m_sound_id = NCS_SE_PL_KOURA_SLIP_MAGMA;
                    m_sound_handle = Audio::play_long(m_sound_handle, 0, m_sound_id, m_cam_space_pos, 0);
                }
                return;
            }
            if (m_sound_id != ground.surface.clps.get_sound_type() + NCS_SE_PL_KOURA_SLIP_NOCODE)
                m_sound_handle = 0;
            m_sound_id = ground.surface.clps.get_sound_type() + NCS_SE_PL_KOURA_SLIP_NOCODE;
            m_sound_handle = Audio::play_long(m_sound_handle, 0, m_sound_id, m_cam_space_pos, 0);
        } else {
            m_sound_handle = 0;
            m_sound_id = 0;
        }
    }

    m_ride_water_b_particle = 0;
    m_ride_water_a_particle = m_ride_water_b_particle;
    m_ride_lava_particle = m_ride_water_a_particle;
    trail.y += FX32_CONST(30);
    m_ride_trail_particle = ParticleFx::EffectSystem::New(
            m_ride_trail_particle, PTCL_SHELL_RIDE_TRAIL, trail.x, trail.y, trail.z, 0, 0
    );
}

void daShl_c::vanish_on_water()
{
    if (!m_mesh_clsn.is_on_ground())
        return;
    dBgPi* floor = m_mesh_clsn.get_floor_result();
    if (!surface_info_test_flag0_x20((int*)&floor->surface))
        return;
    poof_dust();
    mark_for_destruction();
}

extern "C" ShlState s_shell_idle_state = {
    &daShl_c::st_idle_init,
    &daShl_c::st_idle_main,
};
extern "C" ShlStateEnd s_shell_sliding_state = {
    { &daShl_c::st_sliding_init, &daShl_c::st_sliding_main },
};
extern "C" ShlState s_shell_ridden_state = {
    &daShl_c::st_ridden_init,
    &daShl_c::st_ridden_main,
};
extern "C" ShlState s_shell_held_state = {
    &daShl_c::st_held_init,
    &daShl_c::st_held_main,
};
