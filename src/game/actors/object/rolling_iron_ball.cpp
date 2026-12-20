#pragma defer_codegen off

#include "game/actors/object/rolling_iron_ball.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/model/model_simple.h"
#include "game/actor/game_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox.h"
#include "audio/sound_player.h"
#include "msl/msl_core.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/fx/fx_coprocessor.h"
#include "game/stage/area_ids.h"

#define MFLAG_CLIP_BEHAVIOR 0x1

#define IBL_SHADOW_OFFSET 0x32
#define IBL_SHADOW_DEPTH_GROUND 0x28
#define IBL_SHADOW_DEPTH_AIR 0x190
#define IBL_SHADOW_RADIUS 0xc8
#define IBL_SHADOW_ALPHA 0xf
#define IBL_KILL_MODE 3
#define IBL_KILL_RESULT_BREAK 2
#define IBL_SLOPE_PUSH 3
#define IBL_MAX_BALLS_BOMBHEI 3
#define IBL_MAX_BALLS 6
#define IBL_PLAYER_POS_OFFSET 0x5c
#define IBL_PARAM_MASK 0xf
#define IBL_SPAWN_DELAY_SHORT 63
#define IBL_SPAWN_DELAY 127

inline void* ParticleFx::EffectSystem::new_simple(u32 id, const FxVec3& pos)
{
    return new_simple(id, pos.x, pos.y, pos.z);
}

enum {
    da_ibl_actor_player = 191,
    da_ibl_actor_ironball = 220
};

enum {
    da_ibl_hit_mega = 0x10,
    da_ibl_hit_attack = 0x3c0
};

enum {
    da_ibl_death_knocked = 8
};

enum {
    da_ibl_snd_land = 0x40,
    da_ibl_snd_roll = 0x8a,
    da_ibl_snd_break = 0x173,
    da_ibl_snd_hit_not_broken = 0xb5
};

enum {
    da_ibl_ptcl_break = 0xf
};

void play_bank3_sound_at_position(unsigned int a, const FxVec3* p);

extern signed char g_current_sublevel;
extern int g_level_min_y;

typedef void (daIbl_c::*ibl_kind_handler)();

enum DaIblCAssetId {
    ASSET_IRON_BALL_BMD = 0x9c00
};

ModelFileRef g_iron_ball_model_file(ASSET_IRON_BALL_BMD);

ibl_kind_handler g_ibl_kind_handlers[5] = {
    &daIbl_c::spawner_behavior,  &daIbl_c::free_roll_behavior, &daIbl_c::path_behavior,
    &daIbl_c::roll_off_behavior, &daIbl_c::path_behavior,
};

daIbl_c::~daIbl_c()
{ }

s32 daIbl_c::on_aimed_at_with_egg()
{
    return FX32_CONST(130);
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == da_ibl_actor_player;
}

void daIbl_c::check_contact()
{
    daPly_c* a;
    u32 fl;
    u32 id = md_cc_ac_c.other_owner;

    if (id == 0)
        return;
    dActor_c* actor = dActor_c::find_with_id(id);
    if (actor == 0)
        return;
    {
        if (!is_player_actor(actor))
            return;
    }
    a = static_cast<daPly_c*>(actor);
    if (a->m_is_vanish != 0)
        return;
    fl = md_cc_ac_c.hit_flags;
    if ((fl & da_ibl_hit_mega) != 0) {
        Vector316 s;
        u32 r = on_aimed_at_with_egg();
        m_pos.y += r;
        s.x = 0;
        s.y = 0;
        s.z = 0;
        kill_by_invincible_char(s, *a, 0);
        m_with_mesh_clsn.clear_ground_flag();
        return;
    }
    if ((fl & da_ibl_hit_attack) != 0) {
        if (a->create_param == PLAYER_CHAR_WARIO) {
            ParticleFx::EffectSystem::new_simple(da_ibl_ptcl_break, m_pos.x, m_pos.y, m_pos.z);
            poof_dust();
            mark_for_destruction();
            play_bank3_sound_at_position(da_ibl_snd_break, &m_cam_space_pos);
            return;
        }
        Audio::play_bank0(da_ibl_snd_hit_not_broken, m_cam_space_pos);
        return;
    }
    {
        FxVec3 v;
        v.x = m_pos.x;
        v.y = m_pos.y;
        v.z = m_pos.z;
        a->hurt(v, 2, FX32_CONST(12), 1, 0, 1);
    }
}

void daIbl_c::update_wall_and_floor()
{
    m_hit_wall = 0;
    if (g_current_sublevel == SUBLEVEL_TIBI_DEKA_T)
        d_bg_ch_actr_update_continuous_no_lava_veneer(&m_with_mesh_clsn);
    else
        m_with_mesh_clsn.update_discrete_no_lava2_veneer();
    if (m_with_mesh_clsn.is_on_wall() != 0) {
        m_with_mesh_clsn.get_wall_result()->surface.copy_normal_to(m_wall_normal);
        short a = CoreLib::atan2(m_wall_normal.x, m_wall_normal.z);
        if (get_subtraction(m_prev_angle.y, a) > DEG(90))
            m_hit_wall = 1;
    }
    if (m_with_mesh_clsn.is_on_ground() == 0)
        return;
    m_with_mesh_clsn.get_floor_result()->surface.copy_normal_to(m_floor_normal);
    if (m_hit_wall != 0)
        return;
    m_pos.x = m_prev_pos.x;
    m_pos.z = m_prev_pos.z;
    if (m_floor_normal.y == 0)
        return;
    int s = FX_MUL(m_floor_normal.x, m_speed.x) + FX_MUL(m_floor_normal.z, m_speed.z);
    m_speed.y = -(FX_Div(s, m_floor_normal.y) + FX32_CONST(8));
}

void daIbl_c::update_model_matrix()
{
    m_model.mat4x3 = g_identity_matrix4x3;
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
    m_shadow_mtx = m_model.mat4x3;
    int k = IBL_SHADOW_OFFSET;
    m_shadow_mtx.t.y = (m_draw_scale.x * k + m_pos.y) >> 3;
    if (m_with_mesh_clsn.is_on_ground() != 0)
        k += IBL_SHADOW_DEPTH_GROUND;
    else
        k += IBL_SHADOW_DEPTH_AIR;
    drop_shadow_rad_height(
            m_shadow_model,
            m_shadow_mtx,
            m_draw_scale.x * IBL_SHADOW_RADIUS,
            k * m_draw_scale.x,
            IBL_SHADOW_ALPHA
    );
}

int daIbl_c::advance_path()
{
    int next_x = m_next_node_pos.x;
    int cur_x = m_pos.x;
    int prev_x = m_prev_node_pos.x;
    int seg_x = next_x - prev_x;
    int next_z = m_next_node_pos.z;
    int cur_z = m_pos.z;
    int prev_z = m_prev_node_pos.z;
    int next_y = m_next_node_pos.y;
    int prev_y = m_prev_node_pos.y;
    int seg_y = next_y - prev_y;
    int seg_z = next_z - prev_z;
    int cur_y = m_pos.y;
    int to_next_y = next_y - cur_y;
    int to_next_x = next_x - cur_x;
    int to_next_z = next_z - cur_z;
    int to_next_sign_x, to_next_sign_z, seg_sign_z, seg_sign_y, seg_sign_x, to_next_sign_y;
    int dot;

    m_heading_to_node = CoreLib::atan2(to_next_x, to_next_z);

    if (seg_x != 0) {
        if (seg_x < 0)
            seg_sign_x = -1;
        else
            seg_sign_x = 1;
    } else {
        seg_sign_x = 0;
    }
    if (seg_y != 0) {
        if (seg_y < 0)
            seg_sign_y = -1;
        else
            seg_sign_y = 1;
    } else {
        seg_sign_y = 0;
    }
    if (seg_z != 0) {
        if (seg_z < 0)
            seg_sign_z = -1;
        else
            seg_sign_z = 1;
    } else {
        seg_sign_z = 0;
    }
    if (to_next_x != 0) {
        if (to_next_x < 0)
            to_next_sign_x = -1;
        else
            to_next_sign_x = 1;
    } else {
        to_next_sign_x = 0;
    }
    if (to_next_y != 0) {
        if (to_next_y < 0)
            to_next_sign_y = -1;
        else
            to_next_sign_y = 1;
    } else {
        to_next_sign_y = 0;
    }
    if (to_next_z != 0) {
        if (to_next_z < 0)
            to_next_sign_z = -1;
        else
            to_next_sign_z = 1;
    } else {
        to_next_sign_z = 0;
    }

    dot = seg_sign_x * to_next_sign_x + seg_sign_y * to_next_sign_y + seg_sign_z * to_next_sign_z;
    if (dot <= 0) {
        int v = m_next_node_pos.x;
        m_prev_node_pos.x = v;
        v = m_next_node_pos.y;
        m_prev_node_pos.y = v;
        v = m_next_node_pos.z;
        m_prev_node_pos.z = v;
        m_path_node_index++;
        if (m_path_node_index >= m_num_path_nodes) {
            m_path_node_index = 0;
        }
        m_path_ptr.get_node(m_next_node_pos, m_path_node_index);
        return (m_path_node_index == 0) ? -1 : 1;
    }
    return 0;
}

void daIbl_c::path_behavior()
{
    int r;
    int vy;

    make_vanish_luigi_work(md_cc_ac_c);
    r = this->update_kill_by_wall_or_ground(&m_with_mesh_clsn, &m_model, IBL_KILL_MODE);
    if (r != 0) {
        if (r != IBL_KILL_RESULT_BREAK)
            return;
        ParticleFx::EffectSystem::new_simple(da_ibl_ptcl_break, m_pos.x, m_pos.y, m_pos.z);
        play_bank3_sound_at_position(da_ibl_snd_break, &m_cam_space_pos);
        return;
    }

    check_contact();
    if (m_death_state == da_ibl_death_knocked)
        return;

    r = advance_path();
    approach_linear(m_prev_angle.y, m_heading_to_node, DEG(11.25));

    if (r == -1) {
        m_variant = da_ibl_kind_roll_off;
        if (m_variant != da_ibl_kind_path_ramp && m_with_mesh_clsn.is_on_ground() != 0) {
            m_speed.y = 0;
            m_pos.y += FX32_CONST(15);
        } else {
            update_wall_and_floor();
        }
    } else {
        int had = (m_hit_wall != 0);
        vy = m_speed.y;
        update_wall_and_floor();
        if (m_hit_wall != 0 && had == 0) {
            m_prev_angle.y = reflect_angle(m_wall_normal.x, m_wall_normal.z, m_prev_angle.y);
            m_roll_sound_handle = 0;
        } else if (m_with_mesh_clsn.is_on_ground() != 0) {
            if (m_with_mesh_clsn.just_hit_ground() != 0) {
                play_bank3_sound_at_position(da_ibl_snd_land, &m_cam_space_pos);
                landing_dust(1);
                if (vy < -FX32_CONST(20))
                    m_speed.y = (int)(-vy + ((u32)-vy >> 31)) >> 1;
                m_roll_sound_handle = 0;
            } else {
                m_roll_sound_handle = Audio::play_long(
                        m_roll_sound_handle, NCS_SEQARC_SCENE, da_ibl_snd_roll, m_cam_space_pos, 0
                );
            }
            if (m_horz_speed >= FX32_CONST(35)) {
                m_horz_speed = FX32_CONST(35);
            } else if (m_variant == da_ibl_kind_path_ramp) {
                approach_linear(m_horz_speed, FX32_CONST(35), FX32_CONST(0.25));
            } else {
                m_speed.x += m_floor_normal.x;
                m_speed.z += m_floor_normal.z;
                m_horz_speed = vec3_horz_len(&m_speed);
            }
        }
    }

    update_pos(0);
    update_model_matrix();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
}

void daIbl_c::roll_off_behavior()
{
    int r;

    make_vanish_luigi_work(md_cc_ac_c);
    r = this->update_kill_by_wall_or_ground(&m_with_mesh_clsn, &m_model, IBL_KILL_MODE);
    if (r != 0) {
        if (r != IBL_KILL_RESULT_BREAK)
            return;

        ParticleFx::EffectSystem::new_simple(da_ibl_ptcl_break, m_pos.x, m_pos.y, m_pos.z);
        play_bank3_sound_at_position(da_ibl_snd_break, &m_cam_space_pos);
        return;
    }

    check_contact();
    update_wall_and_floor();

    if (m_pos.y < m_kill_y || m_hit_wall != 0) {
        ParticleFx::EffectSystem::new_simple(da_ibl_ptcl_break, m_pos);
        play_bank3_sound_at_position(da_ibl_snd_break, &m_cam_space_pos);
        triple_poof_dust();
        mark_for_destruction();
        return;
    }

    if (m_with_mesh_clsn.is_on_ground()) {
        m_speed.x += m_floor_normal.x * IBL_SLOPE_PUSH;
        m_speed.z += m_floor_normal.z * IBL_SLOPE_PUSH;
        m_horz_speed = vec3_horz_len(&m_speed);

        m_prev_angle.y = CoreLib::atan2(m_speed.x, m_speed.z);

        if (m_with_mesh_clsn.just_hit_ground()) {
            play_bank3_sound_at_position(da_ibl_snd_land, &m_cam_space_pos);
            landing_dust(1);

            if (m_speed.y < -FX32_CONST(8))
                m_speed.y = m_speed.y * -3 / 2;
        } else {
            m_roll_sound_handle = Audio::play_long(
                    m_roll_sound_handle, NCS_SEQARC_SCENE, da_ibl_snd_roll, m_cam_space_pos, 0
            );
        }
    }

    {
        int v;
        int lim;

        v = m_speed.y + m_vert_accel;
        lim = m_terminal_velocity;
        if (v >= lim)
            lim = v;
        m_speed.y = lim;
    }

    update_pos_with_only_speed(0);
    update_model_matrix();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
}

void daIbl_c::free_roll_behavior()
{
    int r;
    make_vanish_luigi_work(md_cc_ac_c);
    r = this->update_kill_by_wall_or_ground(&m_with_mesh_clsn, &m_model, IBL_KILL_MODE);
    if (r != 0) {
        if (r != IBL_KILL_RESULT_BREAK)
            return;
        ParticleFx::EffectSystem::new_simple(da_ibl_ptcl_break, m_pos.x, m_pos.y, m_pos.z);
        play_bank3_sound_at_position(da_ibl_snd_break, &m_cam_space_pos);
        return;
    }

    check_contact();
    if (m_death_state == da_ibl_death_knocked)
        return;
    update_wall_and_floor();

    if (m_hit_wall != 0) {
        m_prev_angle.y = reflect_angle(m_wall_normal.x, m_wall_normal.z, m_prev_angle.y);
        m_speed.x = FX_MUL(m_horz_speed, FX_SinIdx((u16)m_prev_angle.y >> 4));
        m_speed.z = FX_MUL(m_horz_speed, FX_CosIdx((u16)m_prev_angle.y >> 4));
        m_speed.x -= m_wall_normal.x * IBL_SLOPE_PUSH;
        m_speed.z -= m_wall_normal.z * IBL_SLOPE_PUSH;
        m_horz_speed = vec3_horz_len(&m_speed);
    } else if (m_with_mesh_clsn.is_on_ground()) {
        m_speed.x += m_floor_normal.x * IBL_SLOPE_PUSH;
        m_speed.z += m_floor_normal.z * IBL_SLOPE_PUSH;
        m_horz_speed = vec3_horz_len(&m_speed);
        if (m_floor_normal.y == FX32_ONE && m_horz_speed > FX32_CONST(28)) {
            m_horz_speed = FX32_CONST(28);
            m_prev_angle.y = CoreLib::atan2(m_speed.x, m_speed.z);
            update_pos_with_horz_speed_and_ang();
        }

        if (m_with_mesh_clsn.just_hit_ground()) {
            play_bank3_sound_at_position(da_ibl_snd_land, &m_cam_space_pos);
            landing_dust(1);
        } else {
            m_roll_sound_handle = Audio::play_long(
                    m_roll_sound_handle, NCS_SEQARC_SCENE, da_ibl_snd_roll, m_cam_space_pos, 0
            );
        }
    }

    {
        int nv = m_speed.y + m_vert_accel;
        int lim = m_terminal_velocity;
        if (nv >= lim)
            lim = nv;
        m_speed.y = lim;
    }
    update_pos_with_only_speed(0);
    update_model_matrix();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
}

void daIbl_c::spawner_behavior()
{
    FxVec3 pos;
    daPly_c* pl;
    u32 r1;

    if (m_state_timer != 0) {
        m_state_timer--;
        return;
    }

    if (g_current_sublevel == SUBLEVEL_BOMBHEI_MAP)
        r1 = IBL_MAX_BALLS_BOMBHEI;
    else
        r1 = IBL_MAX_BALLS;
    if (m_live_balls >= r1)
        return;

    pl = closest_player();
    if (pl == 0)
        return;

    {
        const unsigned char* coords = reinterpret_cast<const unsigned char*>(pl) + IBL_PLAYER_POS_OFFSET;
        pos.x = *reinterpret_cast<const s32*>(coords);
        pos.y = *reinterpret_cast<const s32*>(coords + 4);
        pos.z = *reinterpret_cast<const s32*>(coords + 8);
    }

    if ((create_param & IBL_PARAM_MASK) != da_ibl_kind_path_ramp) {
        if (pos.y >= m_pos.y - FX32_CONST(40))
            return;
    }

    {
        int d = vec3_horz_dist(&m_pos, &pos);
        if (d < m_min_spawn_dist)
            return;
        if (d > m_max_spawn_dist)
            return;
    }

    if (g_current_sublevel == SUBLEVEL_HIGH_MT) {
        if (pos.y < -FX32_CONST(2500))
            return;
        m_state_timer = IBL_SPAWN_DELAY_SHORT;
    } else {
        m_state_timer = IBL_SPAWN_DELAY;
    }

    {
        daIbl_c* a;
        int cc = m_area_id;
        a = (daIbl_c*)dActor_c::spawn(da_ibl_actor_ironball, create_param, m_pos, &m_prev_angle, cc, -1);
        if (a == 0)
            return;
        {
            m_live_balls++;
        }
        a->m_dispenser = this;
    }
}

int daIbl_c::cleanup_resources()
{
    daIbl_c* dispenser = m_dispenser;

    if (dispenser != 0) {
        (dispenser->m_live_balls)--;
    }

    g_iron_ball_model_file.release();
    return 1;
}

int daIbl_c::render()
{
    unsigned char b = m_variant;
    if (b) {
        m_model.render(&m_draw_scale);
    }
    return 1;
}

int daIbl_c::behavior()
{
    (this->*g_ibl_kind_handlers[m_variant])();
    return 1;
}

inline u32 daIbl_c::get_param1() const
{
    return create_param;
}

int daIbl_c::init_resources()
{
    int kind;
    int d;

    m_model.set_file(dExtSimpleModel_c::load_file(g_iron_ball_model_file), 1, -1);
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    m_vert_accel = -FX32_CONST(4);
    m_terminal_velocity = -FX32_CONST(70);
    m_variant = create_param & IBL_PARAM_MASK;

    create_param = get_param1() >> 4;
    kind = m_variant;

    if (kind == da_ibl_kind_path_slope || kind == da_ibl_kind_path_ramp) {
        m_path_ptr.from_id(create_param & IBL_PARAM_MASK);
        m_num_path_nodes = m_path_ptr.count_points();
        m_path_node_index = 0;
        m_prev_node_pos.x = m_pos.x;
        m_prev_node_pos.y = m_pos.y;
        m_prev_node_pos.z = m_pos.z;
        m_path_ptr.get_node(m_next_node_pos, m_path_node_index);
        if (vec3_equal(&m_pos, &m_next_node_pos)) {
            m_path_node_index += 1;
            m_path_ptr.get_node(m_next_node_pos, m_path_node_index);
        }
        advance_path();
        m_prev_angle.y = m_heading_to_node;
        m_kill_y = g_level_min_y;
        d = g_current_sublevel;

        if (d == SUBLEVEL_TIBI_DEKA_T) {
            m_horz_speed = FX32_CONST(10);
            m_draw_scale.x = FX32_CONST(0.5);
            m_draw_scale.y = FX32_CONST(0.5);
            m_draw_scale.z = FX32_CONST(0.5);
            md_cc_ac_c.init(
                    this,
                    FX32_CONST(30),
                    FX32_CONST(30),
                    DCC_CHAR_PROJECTILE | DCC_ENEMY,
                    DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK
            );
            m_with_mesh_clsn.init(this, FX32_CONST(30), FX32_CONST(30), 0, 0);
            m_kill_y = -0x640000;
        } else {
            m_draw_scale.x = FX32_ONE;
            m_draw_scale.y = FX32_ONE;
            m_draw_scale.z = FX32_ONE;
            md_cc_ac_c.init(
                    this,
                    FX32_CONST(100),
                    FX32_CONST(100),
                    DCC_CHAR_PROJECTILE | DCC_ENEMY,
                    DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK
            );
            m_with_mesh_clsn.init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);

            d = g_current_sublevel;
            if (d == SUBLEVEL_TIBI_DEKA_D) {
                m_horz_speed = FX32_CONST(25);
                m_kill_y = 0xfec78000;
            } else if (d == SUBLEVEL_HIGH_MT) {
                m_horz_speed = FX32_CONST(10);
                m_kill_y = 0xff63c000;
            } else {
                if (d == SUBLEVEL_BOMBHEI_MAP)
                    m_horz_speed = FX32_CONST(20);
                else
                    m_horz_speed = FX32_CONST(10);
            }
        }
        update_pos(0);
        m_with_mesh_clsn.set_lim_mov_flag();
    } else if (kind == da_ibl_kind_free_roll) {
        m_flags |= MFLAG_CLIP_BEHAVIOR;
        m_draw_scale.x = FX32_ONE;
        m_draw_scale.y = FX32_ONE;
        m_draw_scale.z = FX32_ONE;
        md_cc_ac_c.init(
                this,
                FX32_CONST(100),
                FX32_CONST(100),
                DCC_CHAR_PROJECTILE | DCC_ENEMY,
                DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK
        );
        m_with_mesh_clsn.init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);
        m_with_mesh_clsn.set_lim_mov_flag();
    } else if (kind == da_ibl_kind_spawner) {
        d = g_current_sublevel;
        if (d == SUBLEVEL_TIBI_DEKA_T) {
            m_min_spawn_dist = FX32_CONST(512);
            m_max_spawn_dist = FX32_CONST(6000);
        } else {
            m_min_spawn_dist = FX32_CONST(1024);
            if (d == SUBLEVEL_TIBI_DEKA_D)
                m_max_spawn_dist = FX32_CONST(7000);
            else if (d == SUBLEVEL_BOMBHEI_MAP)
                m_max_spawn_dist = FX32_CONST(4600);
            else if (d == SUBLEVEL_HIGH_MT)
                m_max_spawn_dist = FX32_CONST(7000);
            else
                m_max_spawn_dist = FX32_CONST(6500);
        }
    }

    m_state_timer = 0;
    m_coin_type = ENEMY_COIN_NONE;
    m_roll_sound_handle = 0;
    m_dispenser = 0;
    m_live_balls = 0;
    return 1;
}

daIbl_c* da_ibl_c_class_init(void)
{
    return new daIbl_c;
}

SpawnInfo<daIbl_c> g_profile_ironball
        = { da_ibl_c_class_init, 0x00dc, 0x0045, 2, 0x64000, 0x7d0000, 0x01800000, 0x01800000 };
