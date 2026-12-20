enum DANknkAssetId {
    ASSET_NOKONOKO_BMD = 0x03ba,
    ASSET_NOKONOKO_DIVE_BCA = 0x03bb,
    ASSET_NOKONOKO_DIVE_ED_BCA = 0x03bc,
    ASSET_NOKONOKO_DIVE_ST_BCA = 0x03bd,
    ASSET_NOKONOKO_RED_BMD = 0x03c0,
    ASSET_NOKONOKO_RUN_BCA = 0x03c1,
    ASSET_NOKONOKO_WAIT1_BCA = 0x03c2,
    ASSET_NOKONOKO_WAIT2_BCA = 0x03c3,
    ASSET_NOKONOKO_WALK_BCA = 0x03c4,
    ASSET_NOKONOKO_WALK_ED_BCA = 0x03c5,
    ASSET_NOKONOKO_WALK_ST_BCA = 0x03c6
};

#include "game/actors/boss/bowser_common.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/game_common.h"
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/animation/frame_control.h"
#include "engine/collision/terrain_query_actor_decls.h"
#include "game/game_decls.h"
#include "game/actor/enemy_decls.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "game/actor/actor_base_decls.h"
#include "engine/collision/hitbox_actor_decls.h"
#include "engine/model/model_shadow_decls.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_pool.h"
#include "engine/collision/surface_hit.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "audio/sound_ids.h"
#include "game/actor/enemy_defeat_ids.h"

#define NKNK_SMALL_SCALE 0x599
#define NKNK_TURN_RANDOM_MASK 0x1fff
#define NKNK_FAR_DIST 0x7FFFFFFF

#define NKNK_SLIDE_DECEL 0x4cc
#define NKNK_DIVE_SLIDE_DECEL 0x800
#define NKNK_WALK_ACCEL 0x4cc
#define NKNK_VERT_SPEED_DIVISOR 30
#define NKNK_RANDOM_COIN_FLIP_BIT 0x8000
#define NKNK_COIN_KIND 2
#define NKNK_KILL_MODE 3
#define NKNK_CLIFF_ANGLE_LIMIT 0x3800
#define NKNK_MATERIAL_NO_SHELL 1
#define NKNK_MATERIAL_SHELL 2
#define NKNK_WALK_STEP_1_FIRST 2
#define NKNK_WALK_STEP_1_LAST 8
#define NKNK_WALK_STEP_2_FIRST 0x13
#define NKNK_WALK_STEP_2_LAST 0x19
#define NKNK_RUN_STEP_1_FIRST 2
#define NKNK_RUN_STEP_1_LAST 5
#define NKNK_RUN_STEP_2_FIRST 8
#define NKNK_RUN_STEP_2_LAST 0xb
#define NKNK_LANDING_DUST_FRAME 0x1e
#define NKNK_DIVE_BOOST_DIV 5
#define NKNK_WAIT_RAND_RANGE 70
#define NKNK_WAIT_MIN_FRAMES 30
#define NKNK_BLUE_COIN_PARAM 2
#define NKNK_DUST_OFFSET_NOKONOKO 0xf
#define NKNK_DUST_OFFSET_SMALL 0xa
#define NKNK_DUST_SELF_DESTRUCT_FLAG 0xf9

#define NKNK_DIST_NONE 0x7fffffff

#define NKNK_FLAGS_BASE 0x10000000

#define NKNK_NUM_ANIM_FILES 9

#define NKNK_UPDATE_RUN_STATE_TIMER_FRAMES_LIMIT 30
#define NKNK_UPDATE_CHASE_SHELL_TURN_TIMER_FRAMES 20
#define NKNK_UPDATE_CHASE_SHELL_TIMER_FRAMES 20
#define NKNK_UPDATE_WALK_NO_SHELL_TIMER_FRAMES 20
#define NKNK_DROP_SHELL_INVINCIBLE_TIMER_FRAMES 10
#define NKNK_SPAWN_LANDING_DUST_LANDING_DUST_TIMER_FRAMES 10

#define NKNK_POS_SHIFT 3

#define NKNK_VULN_FLAGS (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | DCC_COLLECTABLE | DCC_ENEMY | DCC_PLAYER_INTERACT | 0x20800)
#define NKNK_HIT_MASK (DCC_DIVE | DCC_EGG | 0x20000)
#define NKNK_HIT_MASK_2 (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EXPLOSION | DCC_FIRE)
#define NKNK_HIT_MASK_3 (DCC_DIVE | 0x20000)

#define NKNK_SHADOW_ALPHA 15

#define ANIM_WALK_ST 0
#define ANIM_WALK 1
#define ANIM_WALK_ED 2
#define ANIM_RUN 3
#define ANIM_WAIT1 4
#define ANIM_DIVE_ST 6
#define ANIM_DIVE 7
#define ANIM_DIVE_ED 8

#define KOOPA_VARIANT_SHELL 0
#define KOOPA_VARIANT_NO_SHELL 1
#define KOOPA_VARIANT_SMALL 2

#define SHELL_STATE_WAIT_UNTIL_GROUNDED 0
#define SHELL_STATE_WAIT 1
#define SHELL_STATE_WALK 2
#define SHELL_STATE_RUN 3
#define SHELL_STATE_SHELL_SLIDE 4

#define NOSHELL_STATE_WAIT_UNTIL_GROUNDED 0
#define NOSHELL_STATE_CHASE_SHELL 1
#define NOSHELL_STATE_DIVE 2
#define NOSHELL_STATE_SHELL_LOST 3
#define NOSHELL_STATE_WAIT 4
#define NOSHELL_STATE_WALK 5

#define WALK_STATE_START 0
#define WALK_STATE_WALK 1
#define WALK_STATE_END 2

#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191
#define ACTOR_NOKONOKO 203
#define ACTOR_NOKONOKO_S 204
#define ACTOR_SHELL 285
#define ACTOR_BLUE_COIN 290

#define NKNK_NO_TARGET_DIST 0x61a8000

extern AnimationFileRef* const s_nknk_anim_files[9];
extern const int s_nknk_anim_flags[9];

extern SharedFileRef* const s_nknk_model_files[2];
extern SharedFileRef* const s_nknk_shell_model_files[2];
extern ModelFileRef g_shell_green_model_file;
extern ModelFileRef g_shell_red_model_file;

int clps_is_water(int* p);

daNknk_c* da_nknk_c_class_init_nokonoko()
{
    return new daNknk_c;
}

daNknk_c* da_nknk_c_class_init_nokonoko_s()
{
    return new daNknk_c;
}

s32 daNknk_c::on_yoshi_try_eat()
{
    if (m_model_index == 0)
        return YOSHI_EAT_HOLD;
    return YOSHI_EAT_FIRE;
}

void daNknk_c::on_turn_into_egg(daPly_c& player)
{
    if (m_coin_type == ENEMY_COIN_BLUE) {
        if (on_yoshi_try_eat() == YOSHI_EAT_HOLD && !player.is_collecting_cap()) {
            player.register_egg_coin_count(0, 0, 1);
        } else {
            give_player_coins(player, 1, NKNK_COIN_KIND);
        }
    }
    kill_and_track_in_death_table();
}

s32 daNknk_c::on_aimed_at_with_egg()
{
    unsigned short v = actor_id_value;
    int r;
    if (v == ACTOR_NOKONOKO)
        r = 1;
    else
        r = 0;
    if (r != 0)
        r = FX32_CONST(70);
    else
        r = FX32_CONST(37.5);
    return r;
}

int daNknk_c::init_resources()
{
    int i;
    int r, h;
    int kind;
    BMDFile* f;
    unsigned int is_special;

    kind = create_param & 1;
    m_model_index = kind;

    for (i = 0; i < NKNK_NUM_ANIM_FILES; i++)
        dExtFrameCtrl_c::load_file(*s_nknk_anim_files[i]);

    f = dExtSimpleModel_c::load_file(*s_nknk_model_files[m_model_index]);
    if (m_anm_model.set_file(f, 1, -1) == 0)
        return 0;

    if (m_shadow_model.init_cylinder() == 0)
        return 0;

    is_special = actor_id_value == ACTOR_NOKONOKO_S;
    if (is_special) {
        m_koopa_variant = KOOPA_VARIANT_SMALL;
        m_anim_speed = FX32_CONST(2);
        m_scale.x = NKNK_SMALL_SCALE;
        m_scale.y = NKNK_SMALL_SCALE;
        m_scale.z = NKNK_SMALL_SCALE;
        r = FX32_CONST(30);
        h = FX32_CONST(50);
    } else {
        m_koopa_variant = KOOPA_VARIANT_SHELL;
        m_anim_speed = FX32_CONST(1.0);
        m_scale.x = FX32_CONST(0.65);
        m_scale.y = FX32_CONST(0.65);
        m_scale.z = FX32_CONST(0.65);
        r = FX32_CONST(60);
        h = FX32_CONST(100);
        dExtSimpleModel_c::load_file(*s_nknk_shell_model_files[m_model_index]);
    }

    md_cc_c.init(this, r, h, DCC_ENEMY, NKNK_VULN_FLAGS);

    m_state_timer = 0;
    m_walk_state = WALK_STATE_START;
    m_state = SHELL_STATE_WAIT;
    set_anim_by_index(ANIM_WALK_ST);

    m_cliff_state = 0;
    m_invincible_timer = 0;
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);

    m_with_mesh_clsn.start_detecting_water();

    m_coin_type = ENEMY_COIN_BLUE;
    load_blue_coin_model();

    return 1;
}

int daNknk_c::behavior()
{
    int state;
    int kind;

    if (update_kill_by_invincible_char(m_with_mesh_clsn, m_anm_model, NKNK_KILL_MODE) != 0)
        return 1;

    make_vanish_luigi_work(md_cc_c);

    if (update_yoshi_eat(m_with_mesh_clsn) != 0) {
        m_flags = m_flags & ~NKNK_FLAGS_BASE;
        if (spawn_particles_if_hit_other_obj(md_cc_c) != 0) {
            poof_dust();
            spawn_blue_coin();
            kill_and_track_in_death_table();
        }
        if (m_eaten_by_yoshi != 0)
            kill_on_water_floor();
        update_model_matrix_and_shadow();
        md_cc_c.clear();
        if (m_eaten_by_yoshi != 0 && m_spit_out_timer == 0)
            md_cc_c.refresh_frame();
        if (m_koopa_variant == KOOPA_VARIANT_NO_SHELL)
            m_state = NOSHELL_STATE_WAIT;
        else
            m_state = SHELL_STATE_WAIT;
        if (m_with_mesh_clsn.is_on_ground() != 0) {
            m_safe_pos.x = m_pos.x;
            m_safe_pos.y = m_pos.y;
            m_safe_pos.z = m_pos.z;
        }
        return 1;
    }

    if (m_death_state == ENEMY_DEATH_NONE) {
        if (is_too_far_away_from_player(FX32_CONST(1500)) != 0)
            return 1;

        {
            if (m_landing_dust_timer != 0)
                m_landing_dust_timer -= 1;
            m_flags = m_flags | NKNK_FLAGS_BASE;
        }
        update_closest_player(FX32_CONST(1000));

        if (m_state != 0)
            m_anm_model.advance();

        kind = m_koopa_variant;
        state = m_state;
        switch (kind) {
            case KOOPA_VARIANT_SHELL:
            case KOOPA_VARIANT_SMALL:
                update_state_with_shell();
                break;
            case KOOPA_VARIANT_NO_SHELL:
                update_state_no_shell();
                break;
        }

        {
            int ang = m_prev_angle.y;
            m_angle.y = (s16)ang;
            m_state_timer++;
        }
        if (state != m_state || kind != m_koopa_variant) {
            m_state_timer = 0;
            m_walk_state = WALK_STATE_START;
        }
        handle_collision();
        update_pos(&md_cc_c);

        if (m_death_state == ENEMY_DEATH_NONE && m_state != 0) {
            if (is_going_off_cliff(
                        m_with_mesh_clsn, FX32_CONST(50), NKNK_CLIFF_ANGLE_LIMIT, false, true, FX32_CONST(50)
                )
                != 0) {
                m_pos.x = m_safe_pos.x;
                m_pos.y = m_safe_pos.y;
                m_pos.z = m_safe_pos.z;
            } else {
                m_safe_pos.x = m_pos.x;
                m_safe_pos.y = m_pos.y;
                m_safe_pos.z = m_pos.z;
            }
        }

        update_wm_clsn(m_with_mesh_clsn, 0);
        kill_on_water_floor();
        md_cc_c.clear();
        if (m_death_state == ENEMY_DEATH_NONE) {
            if (m_invincible_timer == 0) {
                md_cc_c.refresh_frame();
            } else {
                m_invincible_timer -= 1;
            }
        }
    } else {
        update_death(m_with_mesh_clsn);
    }

    update_model_matrix_and_shadow();
    return 1;
}

int daNknk_c::render()
{
    int b = (m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (b)
        return 1;
    if (m_koopa_variant == KOOPA_VARIANT_NO_SHELL) {
        m_anm_model.show_material(0, NKNK_MATERIAL_NO_SHELL);
        m_anm_model.hide_material(0, NKNK_MATERIAL_SHELL);
    } else {
        m_anm_model.hide_material(0, NKNK_MATERIAL_NO_SHELL);
        m_anm_model.show_material(0, NKNK_MATERIAL_SHELL);
    }
    FxVec3 saved = m_scale;
    if (m_death_state == ENEMY_DEATH_STOMP && m_koopa_variant == KOOPA_VARIANT_SMALL) {
        m_scale.x = FX_MUL(m_scale.x, FX32_CONST(0.5));
        m_scale.y = FX_MUL(m_scale.y, FX32_CONST(0.5));
        m_scale.z = FX_MUL(m_scale.z, FX32_CONST(0.5));
    }
    m_anm_model.render(&m_scale);
    m_scale = saved;
    return 1;
}

void daNknk_c::on_pending_destroy()
{ }

int daNknk_c::cleanup_resources()
{
    int b = actor_id_value == ACTOR_NOKONOKO_S;
    if (b == 0) {
        s_nknk_shell_model_files[m_model_index]->release();
    }
    s_nknk_model_files[m_model_index]->release();
    for (int i = 0; i < NKNK_NUM_ANIM_FILES; ++i) {
        s_nknk_anim_files[i]->release();
    }
    unload_blue_coin_model();
    return 1;
}

void daNknk_c::update_wait()
{
    m_horz_speed = 0;
    if (m_anim_index == ANIM_WALK_ED) {
        if (m_anm_model.finished() == 0)
            return;
        set_anim_by_index(ANIM_WAIT1);
        return;
    }
    if (m_anm_model.will_hit_frame((unsigned short)(m_anm_model.get_frame_count() - 1)) != 0) {
        m_walk_state++;
    } else {
        try_start_run();
        return;
    }
    set_anim_by_index(ANIM_WALK_ST);
    if (m_koopa_variant == KOOPA_VARIANT_NO_SHELL)
        m_state = NOSHELL_STATE_WALK;
    else
        m_state = SHELL_STATE_WALK;
    if (((unsigned int)random_int_internal(&g_actor_rng.value) >> 16) & NKNK_RANDOM_COIN_FLIP_BIT) {
        int r = ((unsigned int)random_int_internal(&g_actor_rng.value) >> 16) & NKNK_TURN_RANDOM_MASK;
        m_target_angle = (s16)(m_prev_angle.y - r);
    } else {
        int r = ((unsigned int)random_int_internal(&g_actor_rng.value) >> 16) & NKNK_TURN_RANDOM_MASK;
        m_target_angle = (s16)(m_prev_angle.y + r);
    }
    try_start_run();
}

void daNknk_c::update_walk_with_shell()
{
    if (m_turning) {
        m_turning = (approach_linear(m_prev_angle.y, m_target_angle, DEG(2.8125)) ^ 1) != 0;
    } else {
        if (m_player_dist >= NKNK_NO_TARGET_DIST) {
            m_target_angle = m_aim_angle;
        }
        m_turning = angle_away_from_wall_or_cliff(m_with_mesh_clsn, m_target_angle);
        approach_linear(m_prev_angle.y, m_target_angle, DEG(2.8125));
    }
    if (m_anim_index == ANIM_WALK) {
        spawn_footstep_dust(
                NKNK_WALK_STEP_1_FIRST, NKNK_WALK_STEP_1_LAST, NKNK_WALK_STEP_2_FIRST, NKNK_WALK_STEP_2_LAST
        );
    }
    switch (m_walk_state) {
        case WALK_STATE_START:
            update_walk_start();
            break;
        case WALK_STATE_WALK:
            update_walk();
            break;
        case WALK_STATE_END:
            update_walk_end();
            break;
    }
    try_start_run();
}

void daNknk_c::update_run()
{
    if (m_anim_index == ANIM_RUN)
        spawn_footstep_dust(
                NKNK_RUN_STEP_1_FIRST, NKNK_RUN_STEP_1_LAST, NKNK_RUN_STEP_2_FIRST, NKNK_RUN_STEP_2_LAST
        );

    if (m_model_index != 0) {
        if (m_state_timer > NKNK_UPDATE_RUN_STATE_TIMER_FRAMES_LIMIT
            && dist_to_closest_player() > FX32_CONST(800)) {
            if (approach_linear(m_horz_speed, 0, FX32_ONE) == 0)
                return;
            m_state = SHELL_STATE_WAIT;
            set_anim_by_index(ANIM_WALK_ED);
            return;
        }
        approach_linear(m_prev_angle.y, m_aim_angle, DEG(5.625));
        approach_linear(m_horz_speed, FX32_CONST(17), FX32_ONE);
        return;
    }

    if (m_player_dist >= NKNK_NO_TARGET_DIST) {
        m_aim_angle += DEG(180);
        m_player_dist = 0;
    }
    if (m_state_timer > NKNK_UPDATE_RUN_STATE_TIMER_FRAMES_LIMIT && m_player_dist > FX32_CONST(800)) {
        if (approach_linear(m_horz_speed, 0, FX32_ONE) == 0)
            return;
        m_state = SHELL_STATE_WAIT;
        set_anim_by_index(ANIM_WALK_ED);
        return;
    }
    approach_linear(m_prev_angle.y, (s16)(m_aim_angle + DEG(180)), DEG(5.625));
    approach_linear(m_horz_speed, FX32_CONST(17), FX32_ONE);
}

void daNknk_c::update_shell_slide()
{
    if (m_horz_speed != 0) {
        if (m_with_mesh_clsn.is_on_wall() != 0) {
            dBgPi* wall = m_with_mesh_clsn.get_wall_result();
            wall->surface.copy_normal_to(m_wall_normal);
            m_prev_angle.y = reflect_angle(m_wall_normal.x, m_wall_normal.z, m_prev_angle.y);
        }
        slide_to_stop(NKNK_SLIDE_DECEL);
        return;
    }

    {
        if (m_timer != 0) {
            m_timer--;
            if (m_timer != 0)
                return;
            set_anim_by_index(ANIM_DIVE_ED);
            return;
        }
    }

    if (m_anm_model.will_hit_frame(NKNK_LANDING_DUST_FRAME) != 0)
        spawn_landing_dust();
    if (m_anm_model.finished() == 0)
        return;
    m_state = SHELL_STATE_WAIT;
    set_anim_by_index(ANIM_WALK_ED);
}

void daNknk_c::wait_until_grounded()
{
    int gr = m_with_mesh_clsn.is_on_ground();
    if (gr == 0)
        return;
    int v = m_koopa_variant;
    if (v == KOOPA_VARIANT_NO_SHELL) {
        m_state = NOSHELL_STATE_WALK;
    } else {
        m_state = SHELL_STATE_WALK;
    }
    set_anim_by_index(ANIM_WALK_ST);
    spawn_landing_dust();
}

void daNknk_c::update_chase_shell()
{
    int dist = NKNK_DIST_NONE;
    dActor_c* other;

    if (m_anim_index == ANIM_RUN)
        spawn_footstep_dust(
                NKNK_RUN_STEP_1_FIRST, NKNK_RUN_STEP_1_LAST, NKNK_RUN_STEP_2_FIRST, NKNK_RUN_STEP_2_LAST
        );

    if (m_turning) {
        m_turning = (approach_linear(m_prev_angle.y, m_target_angle, DEG(2.8125)) ^ 1) != 0;
    } else {
        if (m_player_dist >= NKNK_NO_TARGET_DIST)
            m_target_angle = m_aim_angle;

        other = find_nearest_shell();
        if (other) {
            dist = vec3_dist(&m_pos, &other->m_pos);
            m_target_angle = vec3_horz_angle(&m_pos, &other->m_pos);
        } else {
            m_turning = angle_away_from_wall_or_cliff(m_with_mesh_clsn, m_target_angle);
            if (!m_turning) {
                if (m_turn_timer != 0) {
                    m_turn_timer--;
                } else {
                    if (((unsigned)random_int_internal(&g_actor_rng.value) >> 16) & NKNK_RANDOM_COIN_FLIP_BIT)
                        m_target_angle -= ((unsigned)random_int_internal(&g_actor_rng.value) >> 16)
                                & NKNK_TURN_RANDOM_MASK;
                    else
                        m_target_angle += ((unsigned)random_int_internal(&g_actor_rng.value) >> 16)
                                & NKNK_TURN_RANDOM_MASK;
                    m_turn_timer = NKNK_UPDATE_CHASE_SHELL_TURN_TIMER_FRAMES;
                }
            }
        }

        if (m_player_dist > FX32_CONST(800)
            || (other != 0 && get_subtraction(m_target_angle, (m_prev_angle.y + DEG(180))) < DEG(45))) {
            approach_linear(m_prev_angle.y, m_target_angle, DEG(8.4375));
        } else {
            if (m_model_index != 0)
                approach_linear(m_prev_angle.y, m_aim_angle, DEG(8.4375));
            else
                approach_linear(m_prev_angle.y, (short)(m_aim_angle + DEG(180)), DEG(8.4375));
        }
    }

    if (approach_linear(m_horz_speed, FX32_CONST(20), FX32_ONE) == 0)
        return;
    if (dist >= FX32_CONST(200))
        return;
    if (get_subtraction(m_target_angle, m_prev_angle.y) >= DEG(16.875))
        return;

    m_prev_angle.y = m_target_angle;
    m_state = NOSHELL_STATE_DIVE;
    m_horz_speed += m_horz_speed / NKNK_DIVE_BOOST_DIV;
    m_speed.y = dist / NKNK_VERT_SPEED_DIVISOR;
    set_anim_by_index(ANIM_DIVE_ST);
    m_timer = NKNK_UPDATE_CHASE_SHELL_TIMER_FRAMES;
}

void daNknk_c::update_dive()
{
    dActor_c* found = 0;
    int match = 0;
    if (m_state == NOSHELL_STATE_DIVE) {
        if (md_cc_c.other_owner != 0) {
            found = dActor_c::find_with_id(md_cc_c.other_owner);
            if (found != 0) {
                int t = found->actor_id_value;
                t = (t == 0x11d);
                if (t != 0)
                    match = 1;
            }
        }
    }
    if (match != 0) {
        m_koopa_variant = KOOPA_VARIANT_SHELL;
        m_state = NOSHELL_STATE_WAIT;
        m_horz_speed = m_horz_speed / 2;
        found->mark_for_destruction();
        return;
    }
    if (m_horz_speed != 0) {
        slide_to_stop(NKNK_DIVE_SLIDE_DECEL);
        return;
    }

    {
        if (m_timer != 0) {
            m_timer--;
            if (m_timer != 0)
                return;
            set_anim_by_index(ANIM_DIVE_ED);
            return;
        }
    }

    if (m_anm_model.will_hit_frame(NKNK_LANDING_DUST_FRAME) != 0)
        spawn_landing_dust();
    if (m_anm_model.finished() == 0)
        return;
    if (m_model_index != 0) {
        m_state = NOSHELL_STATE_WALK;
        set_anim_by_index(ANIM_WALK_ST);
        return;
    }
    m_state = NOSHELL_STATE_CHASE_SHELL;
    set_anim_by_index(ANIM_RUN);
}

void daNknk_c::update_walk_no_shell()
{
    int dist = NKNK_DIST_NONE;
    dActor_c* other;

    if (m_anm_model.finished())
        set_anim_by_index(ANIM_WALK);

    if (m_turning) {
        m_turning = (approach_linear(m_prev_angle.y, m_target_angle, DEG(2.8125)) ^ 1) != 0;
    } else {
        if (m_player_dist >= NKNK_NO_TARGET_DIST)
            m_target_angle = m_aim_angle;
        other = find_nearest_shell();
        if (other) {
            dist = vec3_dist(&m_pos, &other->m_pos);
            if (dist < FX32_CONST(200))
                m_target_angle = vec3_horz_angle(&m_pos, &other->m_pos);
        }
        m_turning = angle_away_from_wall_or_cliff(m_with_mesh_clsn, m_target_angle);
        approach_linear(m_prev_angle.y, m_target_angle, DEG(2.8125));
    }

    if (dist < FX32_CONST(200.0) && get_subtraction(m_target_angle, m_prev_angle.y) < DEG(16.875)) {
        m_prev_angle.y = m_target_angle;
        m_state = NOSHELL_STATE_DIVE;
        m_horz_speed = FX32_CONST(24);
        m_speed.y = dist / NKNK_VERT_SPEED_DIVISOR;
        set_anim_by_index(ANIM_DIVE_ST);
        m_timer = NKNK_UPDATE_WALK_NO_SHELL_TIMER_FRAMES;
        return;
    }

    if (m_koopa_variant == KOOPA_VARIANT_SMALL)
        approach_linear(m_horz_speed, FX32_CONST(2), NKNK_WALK_ACCEL);
    else
        approach_linear(m_horz_speed, FX32_CONST(3), NKNK_WALK_ACCEL);

    try_start_run();
}

void daNknk_c::update_model_matrix_and_shadow()
{
    FxVec3 v;
    vec3_asr(&v, &m_pos, NKNK_POS_SHIFT);
    MatrixStack::trans_s(v.x, v.y, v.z);
    MatrixStack::yrot_m(m_angle.y);
    m_anm_model.mat4x3 = g_scratch_mtx;
    int in_mouth = (m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (in_mouth != 0)
        return;
    drop_shadow_rad_height(
            m_shadow_model, m_anm_model.mat4x3, FX32_CONST(80), FX32_CONST(80), NKNK_SHADOW_ALPHA
    );
}

void daNknk_c::update_closest_player(int lim)
{
    m_closest_player = closest_player();

    if (m_closest_player == 0 || vec3_dist(&m_pos, &m_home_pos) > lim) {
        m_aim_angle = vec3_horz_angle(&m_pos, &m_home_pos);
        m_player_dist = NKNK_NO_TARGET_DIST;
    } else {
        FxVec3 v;
        int* src = &m_closest_player->m_pos.x;
        v.x = src[0];
        v.y = src[1];
        v.z = src[2];
        if (vec3_dist(&m_home_pos, &v) > lim) {
            m_player_dist = FX32_CONST(20000);
            return;
        }
        m_player_dist = vec3_dist(&m_pos, &v);
        m_aim_angle = vec3_horz_angle(&m_pos, &v);
    }
}

void daNknk_c::update_walk_start()
{
    if (m_koopa_variant == KOOPA_VARIANT_SMALL) {
        approach_linear(m_horz_speed, FX32_CONST(2), NKNK_WALK_ACCEL);
    } else {
        approach_linear(m_horz_speed, FX32_CONST(3), NKNK_WALK_ACCEL);
    }
    if (m_anm_model.finished() == 0)
        return;
    m_walk_state++;
    m_timer = (u16)(((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10) % NKNK_WAIT_RAND_RANGE
                    + NKNK_WAIT_MIN_FRAMES);
    set_anim_by_index(ANIM_WALK);
}

void daNknk_c::update_walk()
{
    if (m_timer != 0) {
        m_timer--;
        return;
    }
    if (m_anm_model.will_hit_frame((unsigned short)(m_anm_model.get_frame_count() - 1)) == 0)
        return;
    m_walk_state++;
    set_anim_by_index(ANIM_WALK_ED);
}

void daNknk_c::update_walk_end()
{
    approach_linear(m_horz_speed, 0, FX32_ONE);
    int done = m_anm_model.finished();
    if (!done)
        return;
    m_state = SHELL_STATE_WAIT;
    set_anim_by_index(ANIM_WAIT1);
}

void daNknk_c::try_start_run()
{
    daPly_c* o = m_closest_player;
    int d = m_player_dist;
    if (o != 0)
        d = vec3_dist(&m_pos, &o->m_pos);
    if (d >= FX32_CONST(300))
        return;
    int s = get_subtraction(m_aim_angle, m_prev_angle.y);
    if (s >= FX32_CONST(3))
        return;
    if (m_koopa_variant == KOOPA_VARIANT_NO_SHELL)
        m_state = SHELL_STATE_WAIT;
    else
        m_state = SHELL_STATE_RUN;
    set_anim_by_index(ANIM_RUN);
}

void daNknk_c::slide_to_stop(int limit)
{
    int r = m_with_mesh_clsn.is_on_ground();
    if (r == 0)
        return;
    approach_linear(m_horz_speed, 0, limit);
    int x = m_pos.x;
    int y = m_pos.y;
    int z = m_pos.z;
    ParticleFx::running_sliding_dust_at(x, y, z);
}

void daNknk_c::handle_collision()
{
    dActor_c* found;
    int turnAround;
    s32 flags;
    u32 id;

    id = md_cc_c.other_owner;
    if (id == 0)
        return;
    found = dActor_c::find_with_id(id);
    if (found == 0)
        return;

    flags = md_cc_c.hit_flags;
    turnAround = 0;

    if (flags & DCC_MEGA_CHARACTER) {
        Vector316 v;
        v.x = -FX32_CONST(2);
        v.y = turnAround;
        v.z = turnAround;
        kill_by_invincible_char(v, *(daPly_c*)found, FX32_CONST(70));
        return;
    }
    if (flags & NKNK_HIT_MASK) {
        if (m_koopa_variant == KOOPA_VARIANT_SHELL) {
            drop_shell();
            return;
        }
        m_death_state = ENEMY_DEATH_DIVE;
        kill_by_attack(found, (dBgCh_Actr*)turnAround);
        return;
    }
    if (flags & DCC_EXPLOSION) {
        m_death_state = ENEMY_DEATH_EXPLOSION;
        turnAround = 1;
    } else if (flags & NKNK_HIT_MASK_2) {
        if (m_koopa_variant == KOOPA_VARIANT_SHELL) {
            drop_shell();
            if (flags & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK))
                m_prev_angle.y = found->m_angle.y;
        } else {
            if (flags & (DCC_PUNCH | DCC_FIRE))
                m_death_state = ENEMY_DEATH_PUNCH;
            else if (flags & NKNK_HIT_MASK_3)
                m_death_state = ENEMY_DEATH_DIVE;
            else if (flags & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK))
                m_death_state = ENEMY_DEATH_KICK;
            else if (flags & DCC_EXPLOSION)
                m_death_state = ENEMY_DEATH_EXPLOSION;
            else {
                m_death_state = ENEMY_DEATH_STOMP;
                play_bank3_sound_at(NCS_SE_SCT_NOK_DOWN, &m_cam_space_pos);
                m_scale.x = FX32_ONE;
                m_scale.y = FX32_ONE;
                m_scale.z = FX32_ONE;
            }
            kill_by_attack(found, 0);
            return;
        }
    } else {
        daPly_c* player = (daPly_c*)found;
        FxVec3 pl_pos;
        FxVec3 hurt_from;
        int isPlayer;
        isPlayer = (player->actor_id_value == ACTOR_PLAYER) ? 1 : turnAround;
        if (isPlayer != 0) {
            if (player->m_is_metal != 0) {
                if (m_koopa_variant == KOOPA_VARIANT_SHELL) {
                    drop_shell();
                } else {
                    m_death_state = ENEMY_DEATH_EXPLOSION;
                    kill_by_attack(found, 0);
                    return;
                }
            } else {
                {
                    FxVec3* s = &player->m_pos;
                    pl_pos = *s;
                }
                if (player->is_on_shell()) {
                    m_death_state = ENEMY_DEATH_DIVE;
                    turnAround = 1;
                } else if (jumped_on_by_player(md_cc_c, *player)) {
                    if (m_koopa_variant == KOOPA_VARIANT_SHELL) {
                        drop_shell();
                    } else {
                        m_death_state = ENEMY_DEATH_STOMP;
                        kill_by_attack(found, 0);
                        m_scale.x = FX32_ONE;
                        m_scale.y = FX32_ONE;
                        m_scale.z = FX32_ONE;
                        play_bank3_sound_at(NCS_SE_SCT_NOK_DOWN, &m_cam_space_pos);
                    }
                    ((daPly_c*)found)->bounce_off(FX32_CONST(40));
                    return;
                } else if (player->m_is_vanish == 0 && (md_cc_c.hit_flags & DCC_PLAYER) != 0
                           && m_state != 0) {
                    s32 pw;
                    hurt_from = m_pos;
                    pw = m_horz_speed;
                    if (pw < FX32_CONST(15))
                        pw = FX32_CONST(15);
                    player->hurt(hurt_from, 0, pw, 1, 0, 1);
                    bounce_off_hurt_player();
                    if (m_koopa_variant == KOOPA_VARIANT_SMALL) {
                        poof_dust();
                        spawn_blue_coin();
                        kill_and_track_in_death_table();
                    }
                }
            }
        }
    }

    kill_by_attack(found, &m_with_mesh_clsn);
    if (turnAround)
        m_angle.y = (u16)(m_prev_angle.y + DEG(180));
}

void daNknk_c::drop_shell()
{
    play_bank3_sound_at(NCS_SE_SCT_NOK_CRY, &m_cam_space_pos);
    m_koopa_variant = KOOPA_VARIANT_NO_SHELL;
    m_state = NOSHELL_STATE_SHELL_LOST;
    m_horz_speed = FX32_CONST(20);
    set_anim_by_index(ANIM_DIVE);
    {
        FxVec3 v;
        int z = m_pos.z;
        int y = m_pos.y + FX32_CONST(60);
        v.x = m_pos.x;
        v.y = y;
        v.z = z;
        dActor_c::spawn(ACTOR_SHELL, m_model_index, v, 0, m_area_id, -1);
    }
    m_invincible_timer = NKNK_DROP_SHELL_INVINCIBLE_TIMER_FRAMES;
    play_bank3_sound_at(NCS_SE_SCT_BIGJUMP, &m_cam_space_pos);
}

dActor_c* daNknk_c::find_nearest_shell()
{
    dActor_c* found = 0;
    dActor_c* best = 0;
    fx32 best_dist = NKNK_FAR_DIST;
    while (1) {
        found = dActor_c::find_with_actor_id(ACTOR_SHELL, found);
        if (!found)
            break;
        fx32 d = vec3_dist(&m_pos, &found->m_pos);
        if (d < best_dist) {
            best_dist = d;
            best = found;
        }
    }
    return best;
}

int daNknk_c::dist_to_closest_player()
{
    daPly_c* target = m_closest_player;
    if (!target)
        return NKNK_NO_TARGET_DIST;
    return vec3_dist(&m_pos, &target->m_pos);
}

void daNknk_c::bounce_off_hurt_player()
{
    m_state = 0;
    m_speed.y = FX32_CONST(20);
    m_horz_speed = 0;
}

void daNknk_c::update_state_with_shell()
{
    switch (m_state) {
        case SHELL_STATE_WAIT_UNTIL_GROUNDED:
            wait_until_grounded();
            break;
        case SHELL_STATE_WAIT:
            update_wait();
            break;
        case SHELL_STATE_WALK:
            update_walk_with_shell();
            break;
        case SHELL_STATE_RUN:
            update_run();
            break;
        case SHELL_STATE_SHELL_SLIDE:
            update_shell_slide();
            break;
    }
}

void daNknk_c::update_state_no_shell()
{
    switch (m_state) {
        case NOSHELL_STATE_WAIT_UNTIL_GROUNDED:
            wait_until_grounded();
            break;
        case NOSHELL_STATE_CHASE_SHELL:
            update_chase_shell();
            break;
        case NOSHELL_STATE_DIVE:
            update_dive();
            break;
        case NOSHELL_STATE_SHELL_LOST:
            update_dive();
            break;
        case NOSHELL_STATE_WAIT:
            update_wait();
            break;
        case NOSHELL_STATE_WALK:
            update_walk_no_shell();
            break;
    }
}

void daNknk_c::spawn_blue_coin()
{
    int x = m_pos.x;
    int z = m_pos.z;
    int y = m_pos.y + FX32_CONST(120);
    FxVec3 position;
    position.x = x;
    position.y = y;
    position.z = z;
    dActor_c::spawn(ACTOR_BLUE_COIN, NKNK_BLUE_COIN_PARAM, position, 0, m_area_id, -1);
}

void daNknk_c::set_anim_by_index(int index)
{
    m_anm_model.set_anim((BCAFile*)s_nknk_anim_files[index]->file_ptr, s_nknk_anim_flags[index], m_anim_speed, 0);
    m_anim_index = (u8)index;
}

void daNknk_c::spawn_footstep_dust(
        unsigned int first_start, unsigned int first_end, unsigned int second_start, unsigned short second_end
)
{
    unsigned int h = (unsigned int)(m_anm_model.curr_frame << 4) >> 16;
    if ((h >= first_start && h <= first_end) || (h >= second_start && h <= second_end)) {
        FxVec3 position;
        int k, iscb, index, uid, iscb2;
        short ang;
        ParticleFx::EffectSystem* ps;
        if (m_footstep != 0)
            return;
        m_footstep = 1;
        play_bank3_sound_at(NCS_SE_SCT_LNK_WALK, &m_cam_space_pos);
        if (m_anim_index == 1)
            return;
        ang = (m_angle.y + DEG(90));
        position.x = m_pos.x;
        position.y = m_pos.y;
        position.z = m_pos.z;
        iscb = actor_id_value == ACTOR_NOKONOKO;
        k = iscb ? NKNK_DUST_OFFSET_NOKONOKO : NKNK_DUST_OFFSET_SMALL;
        position.y = position.y + (k << 12);
        if (h <= first_end) {
            index = (unsigned short)ang >> 4;
            position.x -= k * FX_SinIdx(index);
            position.z -= k * FX_CosIdx(index);
        } else {
            index = (unsigned short)ang >> 4;
            position.x += k * FX_SinIdx(index);
            position.z += k * FX_CosIdx(index);
        }
        uid = ParticleFx::EffectSystem::New(0, PTCL_FOOTSTEP_DUST, position.x, position.y, position.z, 0, 0);
        ParticleFx::set_self_destruct_flag(NKNK_DUST_SELF_DESTRUCT_FLAG);
        if (uid == 0)
            return;
        ps = ParticleFx::EffectSystem::from_unique_id(uid);
        if (ps == 0)
            return;
        iscb2 = actor_id_value == ACTOR_NOKONOKO;
        if (iscb2)
            ps->callback_scale = (short)FX_MUL(ps->callback_scale, FX32_CONST(0.5));
        else
            ps->callback_scale = (short)FX_MUL(ps->callback_scale, FX32_CONST(0.3125));
    } else {
        m_footstep = 0;
    }
}

void daNknk_c::spawn_landing_dust()
{
    FxVec3 position;
    int t;
    u32 spawned;
    ParticleFx::EffectSystem* particle;

    if (m_landing_dust_timer != 0)
        return;

    position.x = m_pos.x;
    position.y = m_pos.y;
    position.z = m_pos.z;

    t = actor_id_value;
    t = t == ACTOR_NOKONOKO;
    {
        int z_arg = position.z;
        if (t != 0) {
            position.y = position.y + FX32_CONST(15);
        } else {
            position.y = position.y + FX32_CONST(10);
        }

        spawned = ParticleFx::EffectSystem::New(
                0,
                PTCL_LANDING_DUST,
                position.x,
                position.y,
                z_arg,
                (const Vector316f*)((void*)0),
                (dPa_c::level_c::callback_c*)((void*)0)
        );
    }

    ParticleFx::set_self_destruct_flag(PTCL_LANDING_DUST);

    m_landing_dust_timer = NKNK_SPAWN_LANDING_DUST_LANDING_DUST_TIMER_FRAMES;
    if (spawned == 0)
        return;

    particle = ParticleFx::EffectSystem::from_unique_id(spawned);
    if (particle == 0)
        return;

    {
        int t2 = actor_id_value;
        t2 = t2 == ACTOR_NOKONOKO;
        if (t2 != 0) {
            int v = particle->callback_scale;
            int r = FX_MUL(v, FX32_CONST(0.5));
            particle->callback_scale = (short)r;
        } else {
            int v = particle->callback_scale;
            int r = FX_MUL(v, FX32_CONST(0.3125));
            particle->callback_scale = (short)r;
        }
    }
}

void daNknk_c::kill_on_water_floor()
{
    if (!m_with_mesh_clsn.is_on_ground())
        return;
    dBgPi* floor = m_with_mesh_clsn.get_floor_result();
    if (!clps_is_water((int*)&floor->surface))
        return;
    spawn_coin();
    kill_and_track_in_death_table();
}

ModelFileRef g_nokonoko_model_file(ASSET_NOKONOKO_BMD);
ModelFileRef g_nokonoko_red_model_file(ASSET_NOKONOKO_RED_BMD);
AnimationFileRef g_nokonoko_walk_st_animation_file(ASSET_NOKONOKO_WALK_ST_BCA);
AnimationFileRef g_nokonoko_walk_animation_file(ASSET_NOKONOKO_WALK_BCA);
AnimationFileRef g_nokonoko_walk_ed_animation_file(ASSET_NOKONOKO_WALK_ED_BCA);
AnimationFileRef g_nokonoko_run_animation_file(ASSET_NOKONOKO_RUN_BCA);
AnimationFileRef g_nokonoko_wait1_animation_file(ASSET_NOKONOKO_WAIT1_BCA);
AnimationFileRef g_nokonoko_wait2_animation_file(ASSET_NOKONOKO_WAIT2_BCA);
AnimationFileRef g_nokonoko_dive_st_animation_file(ASSET_NOKONOKO_DIVE_ST_BCA);
AnimationFileRef g_nokonoko_dive_animation_file(ASSET_NOKONOKO_DIVE_BCA);
AnimationFileRef g_nokonoko_dive_ed_animation_file(ASSET_NOKONOKO_DIVE_ED_BCA);

extern SharedFileRef* const s_nknk_model_files[2] = {
    &g_nokonoko_model_file,
    &g_nokonoko_red_model_file,
};
extern SharedFileRef* const s_nknk_shell_model_files[2] = {
    &g_shell_green_model_file,
    &g_shell_red_model_file,
};
extern AnimationFileRef* const s_nknk_anim_files[9] = {
    &g_nokonoko_walk_st_animation_file, &g_nokonoko_walk_animation_file,  &g_nokonoko_walk_ed_animation_file,
    &g_nokonoko_run_animation_file,     &g_nokonoko_wait1_animation_file, &g_nokonoko_wait2_animation_file,
    &g_nokonoko_dive_st_animation_file, &g_nokonoko_dive_animation_file,  &g_nokonoko_dive_ed_animation_file,
};
extern const int s_nknk_anim_flags[9] = {
    0x40000000, 0x00000000, 0x40000000, 0x00000000, 0x00000000,
    0x00000000, 0x40000000, 0x40000000, 0x40000000,
};
