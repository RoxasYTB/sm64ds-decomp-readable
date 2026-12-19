enum DaPopoiCAssetId {
    ASSET_POPOI_BMD = 0x040d,
    ASSET_POPOI_ATTACK_BCA = 0x040e,
    ASSET_POPOI_MOVE1_BCA = 0x040f,
    ASSET_POPOI_MOVE2_BCA = 0x0410
};

#include "game/game_common.h"
#include "base_types.h"
#include "game/actors/enemy/heave_ho.h"
#include "engine/model/model_simple.h"
#include "game/player/player_actor.h"
#include "engine/animation/frame_control.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "game/game_decls.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"
#include "engine/math/matrix_stack.h"
#include "game/stage/area_ids.h"

#define POPOI_UPDATE_WANDER_STATE_TIMER_FRAMES 20
#define POPOI_CLIFF_MAX_SLOPE 0x2888
#define POPOI_MAX_FLOOR_PITCH 0x100
#define POPOI_WALL_CLSN_MODE 2
#define POPOI_HEADING_MASK 0xf
#define POPOI_DURATION_RANDOM_MASK 0x3f
#define POPOI_DURATION_BASE_FRAMES 170
#define POPOI_RETURN_TIMER_FRAMES 100
#define POPOI_TURN_AWAY_RATE 0x500
#define POPOI_TURN_AWAY_DONE_ANGLE 0x100
#define POPOI_CHASE_SLOWDOWN_STEP 20
#define POPOI_CHASE_SLOWDOWN_BASE 5
#define POPOI_THROW_HORZ_SPEED FX32_CONST(40)
#define POPOI_THROW_VERT_SPEED FX32_CONST(112)
#define POPOI_ENTER_PAUSE_STATE_TIMER_FRAMES 70
#define POPOI_UPDATE_TURN_AWAY_STATE_COOLDOWN_FRAMES 30

typedef int (daPopoi_c::*popoi_pmf)();

struct DaPopoiStateRecord {
    int (daPopoi_c::*enter)();
    int (daPopoi_c::*update)();
};

struct PopoiTurnAwayRec {
    DaPopoiStateRecord state;
    u8 tail_fill[0x18];

    PopoiTurnAwayRec()
    {
        state.enter = &daPopoi_c::enter_turn_away_state;
        state.update = &daPopoi_c::update_turn_away_state;
    }
};

extern ModelFileRef g_popoi_model_file;
extern AnimationFileRef g_popoi_attack_animation_file;
extern AnimationFileRef g_popoi_move1_animation_file;
extern AnimationFileRef g_popoi_move2_animation_file;
extern DaPopoiStateRecord s_popoi_wander_state;
extern DaPopoiStateRecord s_popoi_pause_state;
extern DaPopoiStateRecord s_popoi_chase_state;
extern PopoiTurnAwayRec s_popoi_turn_away_state;
extern DaPopoiStateRecord s_grab_state;

extern "C" {
extern int g_water_height;
extern signed char g_current_sublevel;
extern FxVec3 s_popoi_sensor_offset;
}
void play_bank3_sound_at_position(unsigned int id, const FxVec3* pos);

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == da_popoi_actor_player;
}

static inline int is_no_control(daPly_c* player)
{
    return player->m_is_no_control != 0;
}

int* da_popoi_c_class_init(void)
{
    return (int*)new daPopoi_c;
}

int daPopoi_c::init_resources()
{
    FxVec3 v;
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_popoi_model_file), 1, -1);
    dExtFrameCtrl_c::load_file(g_popoi_attack_animation_file);
    dExtFrameCtrl_c::load_file(g_popoi_move1_animation_file);
    dExtFrameCtrl_c::load_file(g_popoi_move2_animation_file);
    m_vert_accel = -FX32_CONST(1.0);
    m_terminal_velocity = -FX32_CONST(30);
    md_cc_ac_c.init(this, FX32_CONST(82), FX32_CONST(82), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    v.x = s_popoi_sensor_offset.x;
    v.y = s_popoi_sensor_offset.y;
    v.z = s_popoi_sensor_offset.z;
    md_cc_ac_pos_c.init(this, v, FX32_CONST(84), FX32_CONST(50), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    m_angle.y = m_prev_angle.y;
    m_with_mesh_clsn.init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);
    m_caught_player = 0;
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_anm_model.speed = FX32_ONE;
    m_saved_pos.x = m_pos.x;
    m_saved_pos.y = m_pos.y;
    m_saved_pos.z = m_pos.z;
    change_state(&s_popoi_wander_state);
    return 1;
}

int daPopoi_c::behavior()
{
    int going_off_cliff;
    FxVec3 floor_normal;
    int slope;
    DaPopoiStateRecord* state;

    if (m_pos.y < g_water_height) {
        m_pos.x = m_home_pos.x;
        m_pos.y = m_home_pos.y;
        m_pos.z = m_home_pos.z;
        return 1;
    }

    dec_if_above0_short(&m_state_timer);
    dec_if_above0_short(&m_cooldown);

    state = m_state;
    if (state->update != 0)
        (this->*state->update)();

    update_pos(&md_cc_ac_pos_c);

    slope = 0;
    if (m_with_mesh_clsn.is_on_ground()) {
        dBgPi* floorResult = m_with_mesh_clsn.get_floor_result();
        floorResult->surface.copy_normal_to(floor_normal);
        slope = get_pitch_along_heading(&floor_normal, m_angle.y);
    }

    going_off_cliff = is_going_off_cliff(
            m_with_mesh_clsn, FX32_CONST(60), POPOI_CLIFF_MAX_SLOPE, 0, 1, FX32_CONST(50)
    );
    if (going_off_cliff != 0 || (slope < 0 ? (s16)-slope : slope) > POPOI_MAX_FLOOR_PITCH) {
        m_pos.x = m_saved_pos.x;
        m_pos.y = m_saved_pos.y;
        m_pos.z = m_saved_pos.z;
    }
    m_saved_pos.x = m_pos.x;
    m_saved_pos.y = m_pos.y;
    m_saved_pos.z = m_pos.z;
    update_wm_clsn(m_with_mesh_clsn, POPOI_WALL_CLSN_MODE);

    m_angle.y = m_prev_angle.y;
    update_model_transform();

    if (m_with_mesh_clsn.is_on_ground() && m_state != &s_grab_state) {
        try_grab_player();
    }
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    md_cc_ac_pos_c.clear();
    md_cc_ac_pos_c.refresh_frame();

    m_anm_model.advance();
    return 1;
}

int daPopoi_c::render()
{
    if (m_pos.y < g_water_height)
        return 1;
    m_anm_model.render(0);
    return 1;
}

void daPopoi_c::on_pending_destroy()
{ }

int daPopoi_c::cleanup_resources()
{
    g_popoi_model_file.release();
    g_popoi_attack_animation_file.release();
    g_popoi_move1_animation_file.release();
    g_popoi_move2_animation_file.release();
    return 1;
}

void daPopoi_c::update_model_transform()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
}

int daPopoi_c::change_state(DaPopoiStateRecord* next)
{
    m_state = next;

    if (m_state->enter == 0)
        return 1;
    return (this->*m_state->enter)();
}

int daPopoi_c::enter_wander_state()
{
    m_target_angle_y
            = ((((unsigned int)random_int_internal(&g_actor_rng.value) >> 8) & POPOI_HEADING_MASK) << 0xc);
    m_state_timer
            = ((((unsigned int)random_int_internal(&g_actor_rng.value) >> 8) & POPOI_DURATION_RANDOM_MASK)
               + POPOI_DURATION_BASE_FRAMES);
    m_anm_model.speed = FX32_ONE;
    m_horz_speed = FX32_CONST(8);
    m_unused_word = 0;
    m_anm_model.set_anim((BCAFile*)g_popoi_move1_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daPopoi_c::update_wander_state()
{
    int dist;
    daPly_c* player;
    struct FxVec3 pp;

    dist = vec3_dist(&m_pos, &m_home_pos);
    m_sound_handle
            = Audio::play_long(m_sound_handle, NCS_SEQARC_SCENE, da_popoi_snd_move_loop, m_cam_space_pos, 0);

    if (is_blocked_ahead() != 0) {
        change_state(&s_popoi_turn_away_state.state);
        return 1;
    }

    if (m_with_mesh_clsn.is_on_wall() != 0) {
        m_pos.x = m_saved_pos.x;
        m_pos.y = m_saved_pos.y;
        m_pos.z = m_saved_pos.z;
    }

    if (dist > FX32_CONST(500)) {
        m_target_angle_y = vec3_horz_angle(&m_pos, &m_home_pos);
        if (m_state_timer < POPOI_UPDATE_WANDER_STATE_TIMER_FRAMES)
            m_state_timer = POPOI_UPDATE_WANDER_STATE_TIMER_FRAMES;
        approach_linear(m_prev_angle.y, m_target_angle_y, DEG(5.625));
    }
    approach_linear(m_prev_angle.y, m_target_angle_y, DEG(1.40625));

    if (m_state_timer < POPOI_RETURN_TIMER_FRAMES)
        m_anm_model.speed = FX32_ONE / (POPOI_RETURN_TIMER_FRAMES - m_state_timer);

    if (m_state_timer == 0) {
        change_state(&s_popoi_pause_state);
        return 1;
    }

    if (m_cooldown != 0)
        return 1;

    player = closest_player();
    if (player != 0) {
        struct FxVec3* src = &player->m_pos;
        pp.x = src->x;
        pp.y = src->y;
        pp.z = src->z;
        if (vec3_dist(&m_home_pos, &pp) < FX32_CONST(1000) && player->m_is_metal == 0
            && player->m_is_mega == 0 && player->get_hurt_state() < 0) {
            change_state(&s_popoi_chase_state);
            return 1;
        }
    }
    return 1;
}

int daPopoi_c::enter_pause_state()
{
    m_horz_speed = 0;
    m_state_timer = POPOI_ENTER_PAUSE_STATE_TIMER_FRAMES;
    m_anm_model.speed = FX32_ONE;
    m_anm_model.set_anim((BCAFile*)g_popoi_move2_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daPopoi_c::update_pause_state()
{
    unsigned short timer = m_state_timer;
    if (timer == 0) {
        change_state(&s_popoi_wander_state);
    }
    return 1;
}

int daPopoi_c::enter_turn_away_state()
{
    m_target_angle_y = m_angle.y + DEG(90);
    m_anm_model.speed = FX32_ONE;
    m_anm_model.set_anim((BCAFile*)g_popoi_move1_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daPopoi_c::update_turn_away_state()
{
    approach_linear(m_prev_angle.y, m_target_angle_y, POPOI_TURN_AWAY_RATE);
    int diff = angle_delta(m_prev_angle.y, m_target_angle_y);
    if (diff < POPOI_TURN_AWAY_DONE_ANGLE) {
        m_cooldown = POPOI_UPDATE_TURN_AWAY_STATE_COOLDOWN_FRAMES;
        change_state(&s_popoi_wander_state);
    }
    return 1;
}

int daPopoi_c::enter_chase_state()
{
    m_state_timer
            = (((unsigned int)random_int_internal(&g_actor_rng.value) >> 8 & POPOI_DURATION_RANDOM_MASK)
               + POPOI_DURATION_BASE_FRAMES);
    m_horz_speed = FX32_CONST(6);
    m_turn_rate = 0;
    m_unused_word = 0;
    m_anm_model.speed = FX32_CONST(2);
    m_anm_model.set_anim((BCAFile*)g_popoi_move1_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daPopoi_c::update_chase_state()
{
    struct FxVec3 pv;
    struct FxVec3* pp;
    int dist;
    daPly_c* p;
    unsigned short spd;

    dist = vec3_dist(&m_pos, &m_home_pos);

    if (is_blocked_ahead() != 0) {
        change_state(&s_popoi_turn_away_state.state);
        return 1;
    }

    if (m_with_mesh_clsn.is_on_wall() != 0) {
        m_pos.x = m_saved_pos.x;
        m_pos.y = m_saved_pos.y;
        m_pos.z = m_saved_pos.z;
    }

    p = closest_player();
    if (p != 0) {
        pp = &p->m_pos;
        pv.x = pp->x;
        pv.y = pp->y;
        pv.z = pp->z;
        m_target_angle_y = vec3_horz_angle(&m_pos, &pv);
    }

    approach_linear(m_prev_angle.y, m_target_angle_y, m_turn_rate);
    approach_linear(m_turn_rate, DEG(8.4375), DEG(1.40625));

    m_sound_handle
            = Audio::play_long(m_sound_handle, NCS_SEQARC_SCENE, da_popoi_snd_move_loop, m_cam_space_pos, 0);

    spd = m_state_timer;
    if (spd < POPOI_RETURN_TIMER_FRAMES) {
        m_anm_model.speed = FX32_CONST(1) / (POPOI_CHASE_SLOWDOWN_BASE - spd / POPOI_CHASE_SLOWDOWN_STEP);
    }

    if (dist > FX32_CONST(1500) || m_state_timer == 0 || is_blocked_ahead() != 0)
        change_state(&s_popoi_pause_state);

    return 1;
}

int daPopoi_c::enter_grab_state()
{
    m_horz_speed = 0;
    m_anm_model.speed = FX32_ONE;
    m_anm_model.set_anim((BCAFile*)g_popoi_attack_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    return 1;
}

int daPopoi_c::update_grab_state()
{
    FxVec3 v;
    daPly_c* a;
    if (m_caught_player != 0) {
        v.x = s_popoi_sensor_offset.x;
        v.y = s_popoi_sensor_offset.y;
        v.z = s_popoi_sensor_offset.z;
        md_cc_ac_pos_c.set_pos_relative_to_actor(v);
        if (md_cc_ac_pos_c.other_owner != 0) {
            a = (daPly_c*)dActor_c::find_with_id(md_cc_ac_pos_c.other_owner);
            if (a != 0) {
                if (a == m_caught_player) {
                    if (a->m_is_metal == 0) {
                        if (a->m_is_mega == 0) {
                            if (!is_no_control(a)) {
                                if (a->get_hurt_state() < 0) {
                                    if ((a)->knock_back(
                                                POPOI_THROW_HORZ_SPEED,
                                                POPOI_THROW_VERT_SPEED,
                                                (short)(m_angle.y + DEG(180))
                                        )
                                        != 0) {
                                        m_caught_player = 0;
                                        play_bank3_sound_at_position(
                                                da_popoi_snd_throw_player, &m_cam_space_pos
                                        );
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if (m_anm_model.finished() != 0) {
        change_state(&s_popoi_pause_state);
    }
    return 1;
}

void daPopoi_c::try_grab_player()
{
    FxVec3 v;
    daPly_c* a;
    v.x = s_popoi_sensor_offset.x;
    v.y = s_popoi_sensor_offset.y;
    v.z = s_popoi_sensor_offset.z;
    md_cc_ac_pos_c.set_pos_relative_to_actor(v);
    if (md_cc_ac_pos_c.other_owner == 0)
        return;
    a = (daPly_c*)dActor_c::find_with_id(md_cc_ac_pos_c.other_owner);
    if (a == 0)
        return;
    if (!is_player_actor(a))
        return;
    if (a->m_is_metal == 1)
        return;
    if (a->m_is_mega == 1)
        return;
    if (is_no_control(a) == 1)
        return;
    if (a->get_hurt_state() >= 0)
        return;
    if (a->is_collecting_cap() != 0)
        return;
    m_caught_player = a;
    change_state(&s_grab_state);
}

int daPopoi_c::is_blocked_ahead()
{
    int y;

    if (g_current_sublevel == SUBLEVEL_VS_CROSS) {
        dBgCh_Lin ray1;
        dBgCh_Lin ray2;
        FxVec3 start;
        FxVec3 end;
        FxVec3 dir;
        FxVec3 output;

        start.x = 0;
        start.y = 0;
        start.z = 0;
        end.x = 0;
        end.y = 0;
        end.z = 0;
        dir.x = 0;
        dir.y = 0;
        dir.z = 0;
        output.x = 0;
        output.y = 0;
        output.z = 0;

        start.x = m_pos.x;
        y = m_pos.y;
        start.y = y;
        start.z = m_pos.z;
        start.y = y + FX32_CONST(40);
        dir.z = FX32_CONST(200);
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
        MTX_MultVec43(&dir, &g_scratch_mtx, &output);
        {
            int sx = start.x;
            int ox = output.x;
            int sy = start.y;
            int size_value = start.z;
            int oy;
            int oz;
            end.x = sx;
            end.x = sx + ox;
            oy = output.y;
            oz = output.z;
            end.y = sy;
            end.y = sy + oy;
            end.z = size_value;
            end.z = size_value + oz;
        }
        ray1.set_obj_and_line(start, end, this);

        start.x = m_pos.x;
        y = m_pos.y;
        start.y = y;
        start.z = m_pos.z;
        start.y = y + FX32_CONST(40);
        dir.x = 0;
        dir.y = 0;
        dir.z = FX32_CONST(44);
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, DEG(67.5));
        MTX_MultVec43(&dir, &g_scratch_mtx, &output);
        {
            int sx = start.x;
            int ox = output.x;
            int sy = start.y;
            int size_value = start.z;
            int oy;
            int oz;
            end.x = sx;
            end.x = sx + ox;
            oy = output.y;
            oz = output.z;
            end.y = sy;
            end.y = sy + oy;
            end.z = size_value;
            end.z = size_value + oz;
        }
        ray2.set_obj_and_line(start, end, this);

        if (ray1.detect_clsn() != 0 || ray2.detect_clsn() == 0) {
            m_pos.x = m_saved_pos.x;
            m_pos.y = m_saved_pos.y;
            m_pos.z = m_saved_pos.z;
            m_horz_speed = 0;
            return 1;
        }
    }
    return 0;
}

ModelFileRef g_popoi_model_file(ASSET_POPOI_BMD);
AnimationFileRef g_popoi_attack_animation_file(ASSET_POPOI_ATTACK_BCA);
AnimationFileRef g_popoi_move1_animation_file(ASSET_POPOI_MOVE1_BCA);
AnimationFileRef g_popoi_move2_animation_file(ASSET_POPOI_MOVE2_BCA);

DaPopoiStateRecord s_popoi_wander_state = {
    &daPopoi_c::enter_wander_state,
    &daPopoi_c::update_wander_state,
};

DaPopoiStateRecord s_popoi_pause_state = {
    &daPopoi_c::enter_pause_state,
    &daPopoi_c::update_pause_state,
};

DaPopoiStateRecord s_popoi_chase_state = {
    &daPopoi_c::enter_chase_state,
    &daPopoi_c::update_chase_state,
};

PopoiTurnAwayRec s_popoi_turn_away_state;

DaPopoiStateRecord s_grab_state = {
    &daPopoi_c::enter_grab_state,
    &daPopoi_c::update_grab_state,
};
