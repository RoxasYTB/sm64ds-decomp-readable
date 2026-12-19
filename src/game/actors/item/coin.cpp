#pragma defer_codegen off

#include "game/game_common.h"
#include "game/game_mode.h"
#include "nitro/fx/fx_types.h"
#include "game/actors/item/coin.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_simple.h"
#include "game/player/player_actor.h"
#include "game/actors/item/power_star.h"
#include "game/actors/item/star_marker.h"
#include "game/actors/object/brick_block.h"
#include "engine/collision/surface_attributes.h"
#include "engine/model/model_base.h"
#include "engine/collision/terrain_query_actor.h"
#include "audio/sound_player.h"
#include "msl/msl_core.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "game/actors/object/blue_coin_switch.h"
#include "game/actors/object/lava_puzzle_manager.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_BC_SWITCH 10
#define ACTOR_BLOCK_L 15
#define ACTOR_FL_COIN 79
#define ACTOR_STAR 178
#define ACTOR_STARBASE 180
#define ACTOR_RED_COIN 289
#define ACTOR_BLUE_COIN 290

#define ACTOR_RC_TIKUWA 126
#define ACTOR_RC_KAITEN 129
#define ACTOR_KAITENDAI 156
#define MFLAG_BEYOND_FAR 0x10
#define COIN_YOSHI_MOUTH_BITS 0xe0000
#define COIN_FLAG_LAUNCH_SOUND 2
#define COIN_BOUNCES_MASK 0x1c
#define COIN_FLOOR_STATE_MASK 0xe0
#define COIN_FLOOR_STATE_SHIFT 5
#define COIN_BOUNCE_LIMIT 3
#define COIN_HEAL_PER_COIN 0x100
#define COIN_BLUE_VALUE 5
#define COIN_RED_VALUE 2
#define COIN_NUM_RED_COINS 8
#define COIN_MAX_SPAWN_FILTER 7
#define COIN_NO_FILTER 0xff
#define COIN_SPAWN_FILTER_MASK 7
#define COIN_STAR_NO_MARKER_PARAM 0x40
#define COIN_STAR_100_PARAM 0x20
#define COIN_STAR_COUNT 100
#define COIN_EVENT_100_STAR 0x1f
#define COIN_NUM_STAR_MARKERS 12
#define COIN_MARKER_TYPE 4
#define COIN_BEHAVIOR_MASK 0xf
#define COIN_NUM_BEHAVIORS 9
#define COIN_BEHAVIOR_FIXED_FLOOR 7
#define COIN_BEHAVIOR_NO_SHADOW 8
#define COIN_BEHAVIOR_VS_ONLY 6
#define COIN_BEHAVIOR_FACING 5
#define COIN_PARAM_FLIP 8
#define COIN_PARAM_ANGLE_MASK 0x70
#define COIN_SHADOW_ALPHA 0xf
#define COIN_FOLLOW_FRAMES 65
#define COIN_LAUNCH_FRAMES 450
#define COIN_SLIDE_FRAMES 300
#define COIN_IDLE_FRAMES 250
#define COIN_DEFAULT_FRAMES 210
#define COIN_BLINK_FRAMES 45
#define COIN_TIMER_FOREVER 0xffff
#define COIN_TIMER_LONG 0xf000
#define COIN_BOUNCE_END_FRAMES 15
#define COIN_NO_CLSN_FRAMES 15

namespace Event {
s32 get_bit(u32 bit);
void set_bit(u32 bit);
}

enum {
    COIN_YELLOW = 0,
    COIN_RED = 1,
    COIN_BLUE = 2
};

enum {
    BEHAVIOR_RESTING = 4
};

enum {
    FLOOR_DYNAMIC = 0,
    FLOOR_FIXED = 1,
    FLOOR_NO_SHADOW = 2,
    FLOOR_UNPROBED = 7
};

struct CoinFlagBits {
    u8 active : 1;
    u8 launch_sound_pending : 1;
    u8 bounces : 3;
    u8 floorState : 3;
};

extern "C" int sublevel_to_level(int i);

extern void give_coins(int idx, int amount);
extern int give_red_coins(int i, int amt);
extern s8 num_red_coins(void);
extern void play_bank3_sound_at_position(unsigned int id, const FxVec3* v);
extern int surface_info_test_flag0_x20(int* p);

extern unsigned char g_game_mode;

static inline int IsVsMode(void)
{
    return g_game_mode == GAME_MODE_VS;
}

static inline int is_blue_coin(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_BLUE_COIN;
}

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

daCoin_c::~daCoin_c()
{ }

void daCoin_c::link_to_block()
{
    dActor_c* block;

    if (m_block_scanned)
        return;
    if (m_coin_type != COIN_RED)
        return;
    block = dActor_c::find_with_actor_id(ACTOR_BLOCK_L, 0);
    while (block) {
        if (vec3_dist(&m_pos, &block->m_pos) < FX32_CONST(150)) {
            m_in_brick_block = 1;
            ((daObjBlockL_c*)block)->m_linked_actor = this;
            break;
        }
        block = dActor_c::find_with_actor_id(ACTOR_BLOCK_L, block);
    }
    m_block_scanned = 1;
}

int daCoin_c::kill_if_collected()
{
    daStarBase_c* marker;

    if (get_bit_in_death_table() == 0)
        return 0;
    marker = find_star_marker();
    if (marker)
        marker->spawn_red_coin_star_if_necessary();
    kill_and_track_in_death_table();
    return 1;
}

void daCoin_c::find_floor()
{
    extern signed char g_current_sublevel;

    int off_screen;
    dActor_c* platform;

    off_screen = ((m_flags & MFLAG_OFF_SCREEN) != 0);
    if (off_screen)
        return;

    if (((CoinFlagBits*)&m_coin_flags)->floorState != FLOOR_UNPROBED)
        return;

    if (g_current_sublevel == SUBLEVEL_RAINBOW_CRUISE || g_current_sublevel == SUBLEVEL_KOOPA3_MAP) {
        platform = dActor_c::next_after(0);
        if (platform) {
            do {
                u16 type = platform->actor_id_value;
                if (type == ACTOR_RC_TIKUWA || type == ACTOR_RC_KAITEN || type == ACTOR_KAITENDAI) {
                    int dy = m_pos.y - platform->m_pos.y;
                    int radius = platform->m_clip_radius;
                    int dist = vec3_horz_dist(&m_pos, &platform->m_pos);
                    if (dist < (radius << 3) && dy <= FX32_CONST(500) && dy >= 0) {
                        m_floor_pos_y = platform->m_pos.y + FX32_CONST(50);
                        ((CoinFlagBits*)&m_coin_flags)->floorState = FLOOR_FIXED;
                        return;
                    }
                }
                platform = dActor_c::next_after(platform);
            } while (platform);
        }
    }

    {
        dBgCh_Lin ray;
        dBgPi hit;
        FxVec3 ray_top, ray_bottom;
        ray_bottom.x = m_pos.x;
        ray_bottom.y = m_pos.y;
        ray_bottom.z = m_pos.z;
        ray_top.x = ray_bottom.x;
        ray_top.y = ray_bottom.y;
        ray_top.z = ray_bottom.z;
        ray_top.y += FX32_CONST(20);
        ray_bottom.y -= FX32_CONST(500);
        ray.set_obj_and_line(ray_top, ray_bottom, this);
        if (ray.detect_clsn()) {
            ray.copy_to(hit);
            if (hit.get_clsn_id() != (u32)-1 && dActor_c::find_with_id(hit.get_clsn_id()) != 0) {
                ((CoinFlagBits*)&m_coin_flags)->floorState = FLOOR_DYNAMIC;
            } else {
                FxVec3 pos = ray.get_clsn_pos();
                m_floor_pos_y = pos.y;
                ((CoinFlagBits*)&m_coin_flags)->floorState = FLOOR_FIXED;
            }
        }
    }
}

int daCoin_c::check_in_yoshi_mouth()
{
    unsigned int flag_bits;
    unsigned int in_mouth;
    unsigned int zero;
    u32* flags_ptr;
    unsigned int flags_now;

    flag_bits = m_flags;
    if ((flag_bits & COIN_YOSHI_MOUTH_BITS) != 0) {
        in_mouth = 1;
    } else {
        in_mouth = 0;
    }
    if (in_mouth != 0) {
        return 1;
    }
    zero = 0;
    m_eating_player = (daPly_c*)zero;
    flags_ptr = &m_flags;
    flags_now = *flags_ptr;
    flags_now &= ~COIN_YOSHI_MOUTH_BITS;
    *flags_ptr = flags_now;
    return zero;
}

daStarBase_c* daCoin_c::find_star_marker()
{
    daStarBase_c* marker = 0;
    while (1) {
        marker = (daStarBase_c*)dActor_c::find_with_actor_id(ACTOR_STARBASE, marker);
        if (!marker)
            break;
        if (m_spawn_filter == marker->mStarID)
            if (marker->m_state == 0)
                return marker;
    }
    return 0;
}

void daCoin_c::bounce_off_wall()
{
    if (m_with_mesh_clsn.is_on_wall() == 0)
        return;
    FxVec3 normal;
    dBgPi* wall = m_with_mesh_clsn.get_wall_result();
    wall->surface.copy_normal_to(normal);
    m_prev_angle.y = reflect_angle(normal.x, normal.z, m_prev_angle.y);
}

void daCoin_c::StepProc()
{
    dec_if_above0_byte(&m_no_clsn_timer);
    if (dec_if_above0_short(&m_disappear_timer) == 1) {
        kill_and_track_in_death_table();
        return;
    }
    update_pos(&md_cc_c);
    if (VEC_Mag(&m_speed) > m_with_mesh_clsn.m_radius)
        d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    else
        d_bg_ch_actr_update_discrete_no_lava_veneer(&m_with_mesh_clsn);
    if (!m_with_mesh_clsn.is_on_ground())
        return;
    if (surface_info_test_flag0_x20((int*)&m_with_mesh_clsn.get_floor_result()->surface) == 0)
        return;
    if (m_speed.y > 0)
        return;
    play_bank3_sound_at_position(NCS_SE_SCT_DIVE, &m_cam_space_pos);
    ParticleFx::EffectSystem::new_big_splash(m_pos.x, m_pos.y, m_pos.z);
    m_horz_speed = 0;
    m_vert_accel = -FX32_CONST(0.5);
    m_terminal_velocity = -FX32_CONST(5);
    m_with_mesh_clsn.stop_detecting_water();
}

void daCoin_c::update_model_matrix()
{
    int in_yoshi_mouth;
    int floorState;

    matrix4_x3_from_rotation_y(&m_common_model1.mat4x3, m_angle.y);
    m_common_model1.mat4x3.t.x = m_pos.x >> 3;
    m_common_model1.mat4x3.t.y = m_pos.y >> 3;
    m_common_model1.mat4x3.t.z = m_pos.z >> 3;
    m_common_model2.mat4x3 = m_common_model1.mat4x3;
    m_shadow_mat = g_identity_matrix4x3;
    m_shadow_mat.t.x = m_pos.x >> 3;
    m_shadow_mat.t.y = m_pos.y >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;

    in_yoshi_mouth = m_flags & MFLAG_YOSHI_MOUTH_B;
    in_yoshi_mouth = in_yoshi_mouth != 0;
    if (in_yoshi_mouth)
        return;

    if (((CoinFlagBits*)&m_coin_flags)->active == 0)
        return;

    if (m_coin_type == COIN_RED) {
        if (m_in_brick_block != 0)
            return;
    }

    floorState = ((CoinFlagBits*)&m_coin_flags)->floorState;
    if (floorState == FLOOR_DYNAMIC) {
        drop_shadow_rad_height(
                m_shadow_model, m_shadow_mat, FX32_CONST(80), FX32_CONST(500), COIN_SHADOW_ALPHA
        );
        m_clip_radius = FX32_CONST(62.5);
        return;
    }
    if (floorState != FLOOR_FIXED)
        return;

    {
        int depth = m_pos.y - m_floor_pos_y;
        m_clip_radius = (depth + FX32_CONST(80)) >> 3;
        drop_shadow_rad_height(
                m_shadow_model, m_shadow_mat, FX32_CONST(80), depth + FX32_CONST(40), COIN_SHADOW_ALPHA
        );
    }
}

void daCoin_c::collect_blue_coin(daPly_c* player)
{
    m_disappear_timer = 0;
    kill_and_track_in_death_table();
    play_bank3_sound_at_position(NCS_SE_SCT_BLUE_COIN, &m_cam_space_pos);
    give_coins(player->m_player_no, COIN_BLUE_VALUE);
    player->heal(COIN_BLUE_VALUE * COIN_HEAL_PER_COIN);
}

void daCoin_c::collect_red_coin(daPly_c* player)
{
    FxVec3 pos;
    FxVec3 star_pos;
    FxVec3 popup_pos;
    daStarBase_c* marker;
    daStar_c* star;
    FxVec3* marker_pos;
    u8 filter;

    m_disappear_timer = 0;
    kill_and_track_in_death_table();
    if (player->m_is_underwater != 0)
        Audio::play_bank3(NCS_SE_SCT_COIN_WATER, m_cam_space_pos);
    else
        Audio::play_bank3(NCS_SE_SCT_COIN_OUTDOOR, m_cam_space_pos);

    filter = m_spawn_filter;
    if (filter != 0 && filter <= COIN_MAX_SPAWN_FILTER) {
        give_red_coins(player->m_player_no, 1);
        pos = m_pos;
        pos.y += FX32_CONST(100);
        popup_pos = pos;
        spawn_number(popup_pos, num_red_coins(), 0, 0, 0);
        sound_play_bank2_2_d(num_red_coins() + NCS_SE_SYS_REDCOIN);
    }

    give_coins(player->m_player_no, COIN_RED_VALUE);
    player->heal(COIN_RED_VALUE * COIN_HEAL_PER_COIN);
    if (num_red_coins() != COIN_NUM_RED_COINS)
        return;
    marker = find_star_marker();
    if (marker == 0)
        return;
    marker_pos = &marker->m_pos;
    star_pos = *marker_pos;
    star_pos.y += FX32_CONST(120);
    star = (daStar_c*)dActor_c::spawn(
            ACTOR_STAR, m_spawn_filter | COIN_STAR_NO_MARKER_PARAM, star_pos, 0, marker->m_area_id, -1
    );
    if (star == 0)
        return;
    if (m_area_id != star->m_area_id)
        star->m_area_id = -1;
    star->add_star_marker();
    star->m_star_flags |= daStar_c::FLAG_COIN_REWARD;
    star->m_marker_id = marker->unique_id;
    marker->m_bits.spawned = 1;
}

void daCoin_c::collect_yellow_coin(daPly_c* player)
{
    m_disappear_timer = 0;
    kill_and_track_in_death_table();
    if (player->m_is_underwater)
        Audio::play_bank3(NCS_SE_SCT_COIN_WATER, m_cam_space_pos);
    else
        Audio::play_bank3(NCS_SE_SCT_COIN_OUTDOOR, m_cam_space_pos);
    give_coins(player->m_player_no, 1);
    player->heal(COIN_HEAL_PER_COIN);
}

void spawn_hundred_coin_star(char* raw)
{
    extern signed char g_current_sublevel;
    extern short g_num_coins[];

    daPly_c* player = (daPly_c*)raw;
    daStar_c* star;
    struct FxVec3 spawn_pos;
    struct FxVec3* player_pos;
    int y;
    if (Event::get_bit(COIN_EVENT_100_STAR))
        return;
    if (sublevel_to_level(g_current_sublevel) >= COURSE_KOOPA1)
        return;
    if (player == 0)
        return;
    if (g_num_coins[player->m_player_no] < COIN_STAR_COUNT)
        return;
    player_pos = &player->m_pos;
    spawn_pos.x = player_pos->x;
    y = player_pos->y;
    spawn_pos.y = y;
    spawn_pos.z = player_pos->z;
    spawn_pos.y = y + FX32_CONST(300);
    star = (daStar_c*)dActor_c::spawn(ACTOR_STAR, COIN_STAR_100_PARAM, spawn_pos, 0, player->m_area_id, -1);
    if (star == 0)
        return;
    Event::set_bit(COIN_EVENT_100_STAR);
    star->add_star_marker();
}

int daCoin_c::check_player_hit()
{
    unsigned int player_id = md_cc_c.other_owner;
    if (player_id != 0) {
        daPly_c* player = (daPly_c*)dActor_c::find_with_id(player_id);
        if (player != 0) {
            if (md_cc_c.hit_flags & DCC_PLAYER) {
                m_disappear_timer = 0;
                if (m_coin_type == COIN_RED)
                    collect_red_coin(player);
                else if (m_coin_type == COIN_BLUE)
                    collect_blue_coin(player);
                else
                    collect_yellow_coin(player);
                return 1;
            }
        }
    }
    return 0;
}

void daCoin_c::state_follow_target()
{
    m_disappear_timer += 1;
    {
        int* target_pos = &m_follow_target->m_pos.x;
        m_pos.x = target_pos[0];
        m_pos.y = target_pos[1];
        m_pos.z = target_pos[2];
    }
    m_pos.y += FX32_CONST(200);
    if (m_disappear_timer < COIN_FOLLOW_FRAMES)
        return;
    mark_for_destruction();
    m_disappear_timer = 0;
}

void daCoin_c::state_launch_near_player()
{
    extern signed char g_current_sublevel;

    daPly_c* player;
    int range;
    int speed;

    if (((CoinFlagBits*)&m_coin_flags)->bounces == 0) {
        player = closest_player();
        if (player == 0)
            return;
        range = (g_current_sublevel == SUBLEVEL_SNOW_SLIDER) ? FX32_CONST(600) : FX32_CONST(1200);
        if (vec3_dist(&m_pos, &player->m_pos) > range)
            return;
        speed = player->m_horz_speed;
        if (speed < FX32_CONST(20))
            speed = FX32_CONST(20);
        else if (speed > FX32_CONST(40))
            speed = FX32_CONST(40);
        if (g_current_sublevel == SUBLEVEL_SNOW_SLIDER)
            speed <<= 1;
        m_horz_speed = speed;
        m_speed.y = FX32_CONST(20);
        ((CoinFlagBits*)&m_coin_flags)->bounces++;
        m_with_mesh_clsn.set_lim_mov_flag();
        m_disappear_timer = COIN_LAUNCH_FRAMES;
    }
    if (m_with_mesh_clsn.just_hit_ground()) {
        if (surface_info_test_flag0_x20((int*)&m_with_mesh_clsn.get_floor_result()->surface) == 0) {
            Audio::play_bank3(NCS_SE_SCT_COIN_BOUND, m_cam_space_pos);
            m_speed.y = FX32_CONST(25);
        }
    }
    StepProc();
    bounce_off_wall();
}

void daCoin_c::state_slide_away_from_mario()
{
    StepProc();
    bounce_off_wall();
    if (!m_with_mesh_clsn.just_hit_ground())
        return;
    if (surface_info_test_flag0_x20((int*)&m_with_mesh_clsn.get_floor_result()->surface) != 0)
        return;
    Audio::play_bank3(NCS_SE_SCT_COIN_BOUND, m_cam_space_pos);
    if (m_horz_speed == 0) {
        m_horz_speed = FX32_CONST(19);
        m_disappear_timer = COIN_SLIDE_FRAMES;
    } else {
        if (m_horz_speed > FX32_CONST(19))
            m_horz_speed = FX32_CONST(19);
    }
    m_speed.y = FX32_CONST(35);
    if (dist_to_c_player() < FX32_CONST(1200)) {
        m_prev_angle.y = horz_angle_to_c_player() + DEG(180);
    } else {
        m_prev_angle.y = horz_angle_to_f_player();
    }
}

void daCoin_c::state_bounce()
{
    extern const int s_slope_accel_by_floor_class[];

    FxVec3 normal;
    dBgPi* floor;
    int floorClass;
    int is_fl_coin;
    int bounces;
    int damping;
    CoinFlagBits* bits;
    dActor_c* fl_coin;

    StepProc();
    bounce_off_wall();
    fl_coin = dActor_c::find_with_id(m_puzzle_manager_id);
    if (fl_coin != 0) {
        is_fl_coin = fl_coin->actor_id_value;
        is_fl_coin = is_fl_coin == ACTOR_FL_COIN;
        if (is_fl_coin != 0) {
            if (m_pos.y <= fl_coin->m_pos.y) {
                m_pos.y = fl_coin->m_pos.y;
                Audio::play_bank3(NCS_SE_SCT_COIN_BOUND, m_cam_space_pos);
                bits = (CoinFlagBits*)&m_coin_flags;
                bits->bounces++;
                bounces = ((CoinFlagBits*)&m_coin_flags)->bounces;
                if (bounces < (unsigned)COIN_BOUNCE_LIMIT)
                    damping = ((COIN_BOUNCE_LIMIT - bounces) << 12) / COIN_BOUNCE_LIMIT;
                else
                    damping = FX32_CONST(0.3333);
                m_speed.y = -m_speed.y * damping / 0x1000;
                m_horz_speed >>= 1;
                if (m_speed.y >= -m_vert_accel)
                    return;
                m_speed.y = 0;
                m_horz_speed = 0;
                m_vert_accel = 0;
                m_behavior_type = BEHAVIOR_RESTING;
                return;
            }
        }
    }

    if (m_with_mesh_clsn.is_on_ground() == 0)
        return;

    floor = m_with_mesh_clsn.get_floor_result();
    floorClass = floor->surface.clps.get_floor_class();
    floor->surface.copy_normal_to(normal);

    if (m_with_mesh_clsn.just_hit_ground() != 0) {
        if (surface_info_test_flag0_x20((int*)&m_with_mesh_clsn.get_floor_result()->surface) == 0) {
            if (m_disappear_timer > COIN_TIMER_LONG)
                m_disappear_timer = COIN_BOUNCE_END_FRAMES;
            Audio::play_bank3(NCS_SE_SCT_COIN_BOUND, m_cam_space_pos);
            bits = (CoinFlagBits*)&m_coin_flags;
            bits->bounces++;
            bounces = ((CoinFlagBits*)&m_coin_flags)->bounces;
            if (bounces < (unsigned)COIN_BOUNCE_LIMIT)
                damping = ((COIN_BOUNCE_LIMIT - bounces) << 12) / COIN_BOUNCE_LIMIT;
            else
                damping = FX32_CONST(0.3333);
            m_speed.y = -m_speed.y * damping / 0x1000;
            m_horz_speed >>= 1;
        }
    }

    if (normal.x != 0 || normal.z != 0) {
        int slide = s_slope_accel_by_floor_class[floorClass];
        m_speed.x += normal.x * slide;
        m_speed.z += normal.z * slide;
        m_horz_speed = vec3_horz_len(&m_speed);
        if (m_horz_speed > FX32_CONST(28)) {
            m_horz_speed = FX32_CONST(28);
            update_pos_with_horz_speed_and_ang();
        }
        m_prev_angle.y = CoreLib::atan2(m_speed.x, m_speed.z);
    }

    if (m_with_mesh_clsn.just_hit_ground() != 0)
        return;
    if (surface_info_test_flag0_x20((int*)&m_with_mesh_clsn.get_floor_result()->surface) != 0)
        return;

    if (normal.y != 0) {
        int dot_x = FX_MUL(normal.x, m_speed.x);
        int dot_z = FX_MUL(normal.z, m_speed.z);
        m_speed.y = -(FX_Div(dot_x + dot_z, normal.y) + FX32_CONST(8));
    }

    if ((unsigned)(floorClass - 1) <= 1) {
        m_horz_speed = 0;
    } else {
        m_horz_speed = m_horz_speed * FX32_CONST(0.75) / 0x1000;
    }

    if (m_horz_speed >= FX32_CONST(1.0))
        return;
    m_speed.y = 0;
    m_horz_speed = 0;
    m_vert_accel = 0;
    m_behavior_type = BEHAVIOR_RESTING;
}

void daCoin_c::state_rest()
{
    dec_if_above0_short(&m_disappear_timer);
    dec_if_above0_byte(&m_no_clsn_timer);
    if (m_disappear_timer == 1)
        kill_and_track_in_death_table();
}

void daCoin_c::run_idle()
{
    dActor_c* found;

    link_to_block();
    if (((CoinFlagBits*)&m_coin_flags)->active)
        return;
    if (Event::get_bit(m_spawn_filter) == 0)
        return;
    ((CoinFlagBits*)&m_coin_flags)->active = 1;
    m_behavior_type = BEHAVIOR_RESTING;
    md_cc_c.flags &= ~DCC_DISABLED;
    found = dActor_c::find_with_actor_id(ACTOR_BC_SWITCH, 0);
    if (found) {
        m_disappear_timer = ((daObjBC_Switch_c*)found)->m_coin_timer_seed;
    } else {
        m_disappear_timer = COIN_IDLE_FRAMES;
    }
}

void daCoin_c::state_drop()
{
    StepProc();
    if (m_with_mesh_clsn.is_on_wall())
        m_horz_speed = 0;
    if (m_with_mesh_clsn.is_on_ground()) {
        m_speed.y = 0;
        m_vert_accel = 0;
        m_behavior_type = BEHAVIOR_RESTING;
    }
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

s32 daCoin_c::cleanup_resources()
{
    extern ModelFileRef g_number_model_file;
    extern SharedFileRef* const s_coin_poly32_model_files[];
    extern SharedFileRef* const s_coin_poly4_model_files[];

    dActor_c* manager;
    if (is_actor_id(this, ACTOR_RED_COIN))
        g_number_model_file.release();
    if (m_coin_type == COIN_BLUE) {
        s_coin_poly32_model_files[m_coin_type]->release();
        s_coin_poly4_model_files[m_coin_type]->release();
    }
    untrack_star(m_track_star_id);
    manager = dActor_c::find_with_id(m_puzzle_manager_id);
    if (manager != 0) {
        if (is_actor_id(manager, ACTOR_FL_COIN)) {
            if (((daObjFl_Coin_c*)manager)->m_live_coin_count != 0) {
                ((daObjFl_Coin_c*)manager)->m_live_coin_count--;
            }
        }
    }
    if (m_disappear_timer != 0)
        return 1;
    ParticleFx::EffectSystem::new_simple(PTCL_ITEM_VANISH, m_pos.x, m_pos.y + FX32_CONST(40), m_pos.z);
    return 1;
}

int daCoin_c::render()
{
    int flags;
    int in_yoshi_mouth;

    if (!((CoinFlagBits*)&m_coin_flags)->active)
        return 1;
    flags = m_flags;
    in_yoshi_mouth = (flags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (in_yoshi_mouth)
        return 1;
    {
        unsigned short timer = m_disappear_timer;
        if (timer < COIN_BLINK_FRAMES && (timer & 1))
            return 1;
    }
    if (!(flags & MFLAG_BEYOND_FAR))
        m_common_model1.render(0);
    else
        m_common_model2.render(0);
    return 1;
}

int daCoin_c::behavior()
{
    typedef void (daCoin_c::*Handler)();
    extern Handler s_coin_states[];

    if ((unsigned int)(m_coin_flags << 0x1e) >> 0x1f) {
        m_coin_flags &= ~COIN_FLAG_LAUNCH_SOUND;
        Audio::play_bank3(NCS_SE_SCT_COINFLY, m_cam_space_pos);
    }
    if (is_blue_coin(this)) {
        if ((unsigned int)(m_coin_flags << 0x1f) >> 0x1f)
            m_area_id = -1;
    }
    if (kill_if_collected() != 0)
        return 1;
    m_angle.y += DEG(16.875);
    if (check_in_yoshi_mouth() != 0) {
        update_model_matrix();
        md_cc_c.clear();
        return 1;
    }
    find_floor();
    m_eating_player = 0;
    if (check_player_hit() != 0)
        return 1;
    (this->*s_coin_states[m_behavior_type])();
    if (!IsVsMode() && is_off_screen(this)) {
        md_cc_c.clear();
        if (m_no_clsn_timer == 0 && VEC_Mag(&m_cam_space_pos) < FX32_CONST(100)) {
            if (m_coin_type != COIN_RED || m_in_brick_block == 0)
                md_cc_c.refresh_frame();
        }
    } else {
        update_model_matrix();
        md_cc_c.clear();
        if (m_no_clsn_timer == 0) {
            if (m_coin_type != COIN_RED || m_in_brick_block == 0)
                md_cc_c.refresh_frame();
        }
    }
    return 1;
}

extern void set_star_marker(int i, dActor_c* actor, int v2);

s32 daCoin_c::init_resources()
{
    extern s8 g_current_sublevel;
    extern u8 g_current_star_id;
    extern dActor_c* g_star_markers[COIN_NUM_STAR_MARKERS];
    extern u8 g_game_mode;
    extern SharedFileRef* const s_coin_poly32_model_files[];
    extern SharedFileRef* const s_coin_poly4_model_files[];
    extern ModelFileRef g_number_model_file;

    s32 cc_radius;
    s32 cc_height;
    s32 m_behavior_slot;
    s8 slot;
    s32 type;

    m_coin_flags = 0;
    cc_radius = FX32_CONST(100);
    m_behavior_slot = param1 & COIN_BEHAVIOR_MASK;
    m_behavior_type = m_behavior_slot;
    cc_height = FX32_CONST(64);
    m_behavior_slot = m_behavior_type;
    if (m_behavior_slot >= COIN_NUM_BEHAVIORS) {
        m_behavior_slot = 1;
        m_behavior_type = m_behavior_slot;
    }
    m_behavior_slot = m_behavior_type;
    if (m_behavior_slot == COIN_BEHAVIOR_NO_SHADOW) {
        m_speed.y = FX32_CONST(20);
        m_vert_accel = -FX32_CONST(4);
        m_terminal_velocity = -FX32_CONST(55);
        *(u8*)((int)&m_coin_flags) = (*(u8*)((int)&m_coin_flags) & ~COIN_FLOOR_STATE_MASK)
                | (FLOOR_NO_SHADOW << COIN_FLOOR_STATE_SHIFT);
    } else if (m_behavior_slot != 1 && m_behavior_slot != COIN_BEHAVIOR_FIXED_FLOOR) {
        if (m_behavior_slot != COIN_BEHAVIOR_FACING) {
            m_speed.y = FX32_CONST(36);
            m_coin_flags |= COIN_FLAG_LAUNCH_SOUND;
        } else {
            u32 flags = param1;
            if (flags & COIN_PARAM_FLIP) {
                m_prev_angle.y = (s16)(((flags & COIN_PARAM_ANGLE_MASK) << 8) + DEG(180));
            } else {
                m_prev_angle.y = (s16)((flags & COIN_PARAM_ANGLE_MASK) << 8);
            }
        }
        m_vert_accel = -FX32_CONST(4);
        m_terminal_velocity = -FX32_CONST(55);
        m_coin_flags &= ~COIN_FLOOR_STATE_MASK;
    } else {
        *(u8*)((int)&m_coin_flags) = (*(u8*)((int)&m_coin_flags) & ~COIN_FLOOR_STATE_MASK)
                | (FLOOR_UNPROBED << COIN_FLOOR_STATE_SHIFT);
        m_floor_pos_y = m_pos.y - FX32_CONST(500);
        if (m_behavior_type == COIN_BEHAVIOR_FIXED_FLOOR) {
            cc_radius = FX32_CONST(50);
            cc_height = FX32_CONST(40);
        }
    }

    m_shadow_mat = g_identity_matrix4x3;

    m_track_star_id = -1;
    m_spawn_filter = COIN_NO_FILTER;

    {
        u16 id;
        int is_red;
        id = actor_id_value;
        is_red = id;
        is_red = (is_red == ACTOR_RED_COIN);
        if (is_red) {
            m_spawn_filter = ((param1 >> 4) & COIN_SPAWN_FILTER_MASK);
            dExtSimpleModel_c::load_file(g_number_model_file);
            m_coin_type = COIN_RED;
            if (sublevel_to_level(g_current_sublevel) == COURSE_EX_LUIGI
                || m_spawn_filter == g_current_star_id) {
                if (get_bit_in_death_table() == 0) {
                    for (slot = 0; slot < COIN_NUM_STAR_MARKERS; slot = (slot + 1)) {
                        if (g_star_markers[slot] == 0) {
                            set_star_marker(slot, this, COIN_MARKER_TYPE);
                            m_track_star_id = slot;
                            break;
                        }
                    }
                }
            }
        } else {
            int is_blue;
            is_blue = id;
            is_blue = (is_blue == ACTOR_BLUE_COIN);
            if (is_blue) {
                m_spawn_filter = ((param1 >> 4) & COIN_SPAWN_FILTER_MASK);
                m_coin_type = COIN_BLUE;
            } else {
                m_coin_type = COIN_YELLOW;
            }
        }
    }

    type = m_coin_type;
    if (type < COIN_BLUE) {
        if (m_common_model1.set_file((BMDFile*)s_coin_poly32_model_files[type]->file_ptr, 1, 1) == 0) {
            return 0;
        }
        if (m_common_model2.set_file((BMDFile*)s_coin_poly4_model_files[m_coin_type]->file_ptr, 1, 1) == 0) {
            return 0;
        }
    } else {
        dExtSimpleModel_c::load_file(*s_coin_poly32_model_files[type]);
        dExtSimpleModel_c::load_file(*s_coin_poly4_model_files[m_coin_type]);
        if (m_common_model1.set_file((BMDFile*)s_coin_poly32_model_files[m_coin_type]->file_ptr, 1, 1) == 0) {
            return 0;
        }
        if (m_common_model2.set_file((BMDFile*)s_coin_poly4_model_files[m_coin_type]->file_ptr, 1, 1) == 0) {
            return 0;
        }
    }

    if (m_shadow_model.init_cylinder() == 0) {
        return 0;
    }

    md_cc_c.init(this, cc_radius, cc_height, DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, DCC_YOSHI_TONGUE);
    m_with_mesh_clsn.init(this, FX32_CONST(60), FX32_CONST(60), 0, 0);
    m_with_mesh_clsn.set_lim_mov_flag();
    m_with_mesh_clsn.start_detecting_water();

    m_behavior_slot = m_behavior_type;
    if (m_behavior_slot == COIN_BEHAVIOR_NO_SHADOW) {
        m_disappear_timer = COIN_BLINK_FRAMES;
        md_cc_c.flags |= DCC_DISABLED;
    } else if (m_behavior_slot == COIN_BEHAVIOR_VS_ONLY && !IsVsMode()) {
        m_disappear_timer = COIN_TIMER_FOREVER;
        md_cc_c.flags |= DCC_DISABLED;
    } else {
        m_disappear_timer = COIN_DEFAULT_FRAMES;
    }

    *(u8*)((int)&m_coin_flags) = (*(u8*)((int)&m_coin_flags) & ~1) | 1;

    m_behavior_slot = m_behavior_type;
    if (m_behavior_slot != 1 && m_behavior_slot != COIN_BEHAVIOR_FIXED_FLOOR) {
        if (m_behavior_slot == COIN_BEHAVIOR_FACING) {
            m_no_clsn_timer = 0;
        } else {
            m_no_clsn_timer = COIN_NO_CLSN_FRAMES;
        }
    } else {
        m_no_clsn_timer = 0;
        if (m_coin_type == COIN_BLUE && (u32)m_spawn_filter < COIN_MAX_SPAWN_FILTER + 1) {
            m_coin_flags &= ~1;
            md_cc_c.flags |= DCC_DISABLED;
        }
    }

    m_coin_flags &= ~COIN_BOUNCES_MASK;
    m_puzzle_manager_id = 0;
    return 1;
}

void daCoin_c::on_turn_into_egg(daPly_c& player)
{
    int coin_type = m_coin_type;

    if (coin_type == COIN_RED) {
        m_pos.y += FX32_CONST(80);
        collect_red_coin(&player);
    } else if (coin_type == COIN_BLUE) {
        collect_blue_coin(&player);
    } else {
        collect_yellow_coin(&player);
    }
}

s32 daCoin_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_SWALLOW;
}

daCoin_c* da_coin_c_class_init_blue_coin()
{
    return new daCoin_c();
}

daCoin_c* da_coin_c_class_init_red_coin()
{
    return new daCoin_c();
}

daCoin_c* da_coin_c_class_init_coin()
{
    return new daCoin_c();
}

extern "C" SpawnInfo<daCoin_c> g_profile_coin = {
    da_coin_c_class_init_coin, 0x0120, 0x009a, 0x20000002, 0x00028000, 0x00028000, 0x01000000, 0x00bb8000,
};

extern "C" SpawnInfo<daCoin_c> g_profile_red_coin = {
    da_coin_c_class_init_red_coin,
    0x0121,
    0x009b,
    ACTOR_FLAG_SPAWN_IF_DEAD | 0x00000002,
    0x00028000,
    0x00028000,
    0x01800000,
    0x00bb8000,
};

extern "C" SpawnInfo<daCoin_c> g_profile_blue_coin = {
    da_coin_c_class_init_blue_coin,
    0x0122,
    0x009c,
    0x00000002,
    0x00028000,
    0x00028000,
    0x01000000,
    0x00bb8000,
};

typedef void (daCoin_c::*coin_handler)();

coin_handler s_coin_states[9] = { &daCoin_c::state_drop,         &daCoin_c::run_idle,
                                  &daCoin_c::state_bounce,       &daCoin_c::state_slide_away_from_mario,
                                  &daCoin_c::state_rest,         &daCoin_c::state_launch_near_player,
                                  &daCoin_c::state_bounce,       &daCoin_c::run_idle,
                                  &daCoin_c::state_follow_target };

extern ModelFileRef g_coin_yellow_poly4_model_file;
extern ModelFileRef g_coin_red_poly4_model_file;
extern ModelFileRef g_coin_blue_poly4_model_file;
extern ModelFileRef g_coin_yellow_poly32_model_file;
extern ModelFileRef g_coin_red_poly32_model_file;
extern ModelFileRef g_coin_blue_poly32_model_file;
extern SharedFileRef* const s_coin_poly4_model_files[3] = {
    &g_coin_yellow_poly4_model_file,
    &g_coin_red_poly4_model_file,
    &g_coin_blue_poly4_model_file,
};
extern SharedFileRef* const s_coin_poly32_model_files[3] = {
    &g_coin_yellow_poly32_model_file,
    &g_coin_red_poly32_model_file,
    &g_coin_blue_poly32_model_file,
};
extern const int s_slope_accel_by_floor_class[6] = { 5, 0, 0, 10, 15, 20 };
