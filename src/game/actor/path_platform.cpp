#pragma defer_codegen off

#include "game/actor/path_platform.h"
#include "base_types.h"
#include "engine/path/path_cursor_decls.h"
#include "game/game_decls.h"
#include "game/game_common.h"
#include "engine/math/approach.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_ids.h"

#define PATHLIFT_MODE_MASK 3
#define PATHLIFT_WAITS_FOR_RIDER    1
#define PATHLIFT_RETURNS_WHEN_LEFT    2

#define PATH_LIFT_STATE_WAIT  0
#define PATH_LIFT_STATE_PATH  1
#define PATH_LIFT_STATE_FALL  2
#define PATH_LIFT_NUM_STATES  3
#define PATH_LIFT_NUM_MODELS  3
#define PATH_LIFT_ACTOR_ID_PATH_LIFT 0x1f
#define PATH_LIFT_ACTOR_ID_RC_CARPET 0x82
#define PATH_LIFT_WAIT_TRIGGER_FRAMES       24
#define PATH_LIFT_RESET_FRAMES              300
#define PATH_LIFT_TURN_FRAMES               20
#define PATH_LIFT_FALL_FRAMES               250
#define PATH_LIFT_FALL_DELAY_FRAMES         60
#define PATH_LIFT_TILTED_FALL_DELAY_FRAMES  30
#define PATH_LIFT_BOUNCE_FRAMES             24

typedef void (dPathLiftActor_c::*path_lift_state_fn)();

struct PathLiftState {
    path_lift_state_fn m_init_slot;
    path_lift_state_fn m_behavior_slot;
    const char* name;
};

struct BMDFile;

extern ModelFileRef g_kokuten_model_file;

extern "C" { }
void play_bank3_sound_at_position(unsigned int id, const FxVec3* cam_space_pos);
void on_path_lift_stood_on(dBgW* collider, dActor_c* lift, dActor_c* rider);

extern PathLiftState s_path_lift_states[];

static inline int is_actor_id(const dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

void d_path_lift_actor_c_emit_deleting_destructor(dPathLiftActor_c* p)
{
    delete p;
}

void d_path_lift_actor_c_emit_destructor(dPathLiftActor_c* p)
{
    p->~dPathLiftActor_c();
}

void dPathLiftActor_c::state_wait()
{ }

void dPathLiftActor_c::state_wait_init()
{
    m_trigger_delay = PATH_LIFT_WAIT_TRIGGER_FRAMES;
    m_wait_timer = PATH_LIFT_RESET_FRAMES;
}

void dPathLiftActor_c::state_fall()
{
    s16 raw;
    s16 v;

    if (returns_when_left() != 0) {
        if (m_after_clsn_ran == 0) {
            if (dec_if_above0_short(&m_wait_timer) == 0) {
                reset_path();
                return;
            }
        } else {
            m_wait_timer = PATH_LIFT_RESET_FRAMES;
        }
    }
    if (dec_if_above0_byte(&m_fall_delay) != 0)
        return;
    if (dec_if_above0_byte(&m_fall_bounce_timer) != 0) {
        raw = m_fall_angle;
        v = FX_SinIdx((u16)raw >> 4);
        m_pos.y = m_fall_start_y + (s32)(u32)((((long long)v << 15) + FX32_CONST(0.5)) >> 12);
        m_fall_angle += DEG(67.5);
        return;
    }
    update_pos(0);
    if (has_nonzero_angle_z() != 0)
        approach_linear(m_angle.x, DEG(67.5), DEG(1.40625));
    if (dec_if_above0_byte(&m_trigger_delay) != 0)
        return;
    if (respawns_after_fall() != 0) {
        reset_path();
        return;
    }
    mark_for_destruction();
}

void dPathLiftActor_c::state_fall_init()
{
    if (is_actor_id(this, PATH_LIFT_ACTOR_ID_RC_CARPET)) {
        m_vert_accel = -FX32_CONST(1.0);
        m_terminal_velocity = -FX32_CONST(30);
    } else {
        m_vert_accel = -FX32_CONST(2);
        m_terminal_velocity = -FX32_CONST(60);
    }
    m_trigger_delay = PATH_LIFT_FALL_FRAMES;
    m_prev_angle.x = m_angle.x;
    m_prev_angle.y = m_angle.y;
    m_prev_angle.z = m_angle.z;
    m_speed.y = 0;
    if (has_nonzero_angle_z() == 0) {
        m_fall_delay = PATH_LIFT_FALL_DELAY_FRAMES;
        m_fall_bounce_timer = 0;
    } else {
        m_fall_delay = PATH_LIFT_TILTED_FALL_DELAY_FRAMES;
        m_fall_bounce_timer = PATH_LIFT_BOUNCE_FRAMES;
        m_fall_angle = 0;
        m_fall_start_y = m_pos.y;
    }
    if (is_actor_id(this, PATH_LIFT_ACTOR_ID_RC_CARPET))
        m_horz_speed = vec3_horz_dist(&m_pos, &m_prev_pos);
}

void dPathLiftActor_c::state_path()
{
    FxVec3 dest_node, src_node, from_dest, segment, step_a, step_b;
    int arrived;
    int pitch_diff;
    int yaw_diff;
    int horz_dist;
    int seg_frames;
    int seg_len;
    int src_idx;
    short target_yaw;
    short target_pitch;
    short pitch_step;
    int dest_dist;

    if (returns_when_left() != 0) {
        if (m_after_clsn_ran == 0) {
            if (dec_if_above0_short(&m_wait_timer) == 0) {
                reset_path();
                return;
            }
        } else {
            m_wait_timer = PATH_LIFT_RESET_FRAMES;
        }
    }

    src_idx = m_curr_path_node - m_path_direction;
    arrived = 0;
    if (m_path.is_looping()) {
        if (m_path_direction > 0) {
            if (src_idx < 0)
                src_idx = m_path.count_points() - 1;
        } else {
            if (src_idx >= (int)m_path.count_points())
                src_idx = 0;
        }
        m_path.get_node(src_node, src_idx);
    } else {
        if (src_idx < 0 || src_idx >= (int)m_path.count_points()) {
            src_node.x = m_pos.x;
            src_node.y = m_pos.y;
            src_node.z = m_pos.z;
        } else {
            m_path.get_node(src_node, src_idx);
        }
    }
    m_path.get_node(dest_node, m_curr_path_node);

    vec3_sub(&from_dest, &m_pos, &dest_node);
    dest_dist = VEC_Mag(&from_dest);
    vec3_sub(&segment, &src_node, &dest_node);
    seg_len = VEC_Mag(&segment);
    seg_frames = FX_Div(seg_len, m_horz_speed) / 0x1000;

    horz_dist = vec3_horz_dist(&src_node, &dest_node);
    if (horz_dist != 0) {
        if (m_path_direction > 0) {
            target_yaw = vec3_horz_angle(&src_node, &dest_node);
            target_pitch = vec3_vert_angle(&src_node, &dest_node);
        } else {
            target_yaw = vec3_horz_angle(&dest_node, &src_node);
            target_pitch = vec3_vert_angle(&dest_node, &src_node);
        }
    } else {
        target_yaw = m_angle.y;
        target_pitch = m_angle.x;
    }

    yaw_diff = angle_delta(m_prev_path_angle.y, target_yaw);
    pitch_diff = angle_delta(m_prev_path_angle.x, target_pitch);
    pitch_step = (pitch_diff / seg_frames);
    approach_linear(m_angle.y, target_yaw, (short)(yaw_diff / seg_frames));
    if (has_nonzero_angle_z() != 0) {
        approach_linear(m_angle.x, target_pitch, pitch_step);
    }

    if (dest_dist == 0 || dest_dist <= m_horz_speed) {
        vec3_mul_scalar(&step_a, &from_dest, FX_Div(m_horz_speed, dest_dist));
        VEC_Subtract(&m_pos, &step_a, &m_pos);
        arrived = 1;
    } else {
        vec3_mul_scalar(&step_b, &from_dest, FX_Div(m_horz_speed, dest_dist));
        VEC_Subtract(&m_pos, &step_b, &m_pos);
    }

    if (arrived == 0)
        return;

    m_curr_path_node += m_path_direction;
    if (m_curr_path_node < 0) {
        if (m_path.is_looping()) {
            m_curr_path_node = m_path.count_points() - 1;
        } else {
            m_trigger_delay = PATH_LIFT_TURN_FRAMES;
            m_path_direction = 1;
            m_curr_path_node += m_path_direction * 2;
        }
    }
    if (m_curr_path_node >= (int)m_path.count_points()) {
        if (m_path.is_looping()) {
            m_curr_path_node = 0;
        } else if (falls_at_path_end() != 0) {
            set_state(PATH_LIFT_STATE_FALL);
        } else {
            m_trigger_delay = PATH_LIFT_TURN_FRAMES;
            m_path_direction = -1;
            m_curr_path_node += m_path_direction * 2;
        }
    }

    m_prev_path_angle.x = m_angle.x;
    m_prev_path_angle.y = m_angle.y;
    m_prev_path_angle.z = m_angle.z;
}

void dPathLiftActor_c::state_path_init()
{
    m_wait_timer = PATH_LIFT_RESET_FRAMES;
}

void dPathLiftActor_c::set_state(int state)
{
    m_state = state;
    int next = m_state;
    (this->*s_path_lift_states[next].m_init_slot)();
}

void dPathLiftActor_c::base_behavior()
{
    PathLiftState& state = s_path_lift_states[m_state];
    (this->*state.m_behavior_slot)();
    m_after_clsn_ran = 0;
}

void dPathLiftActor_c::base_init_resources()
{
    for (int i = 0; i < PATH_LIFT_NUM_MODELS; i++)
        m_models[i].set_file((BMDFile*)g_kokuten_model_file.file_ptr, 1, -1);

    m_path.from_id(create_param & 0xff);
    if (waits_for_rider())
        set_state(PATH_LIFT_STATE_WAIT);
    else
        set_state(PATH_LIFT_STATE_PATH);

    m_prev_path_angle.x = m_angle.x;
    m_prev_path_angle.y = m_angle.y;
    m_prev_path_angle.z = m_angle.z;
    m_initial_pos.x = m_pos.x;
    m_initial_pos.y = m_pos.y;
    m_initial_pos.z = m_pos.z;
    m_initial_angle.x = m_angle.x;
    m_initial_angle.y = m_angle.y;
    m_initial_angle.z = m_angle.z;
    m_mesh_collider.set_stood_on_callback(&on_path_lift_stood_on);
}

void dPathLiftActor_c::reset_path()
{
    m_pos.x = m_initial_pos.x;
    m_pos.y = m_initial_pos.y;
    m_pos.z = m_initial_pos.z;
    m_angle.x = m_initial_angle.x;
    m_angle.y = m_initial_angle.y;
    m_angle.z = m_initial_angle.z;
    m_prev_angle.x = m_initial_angle.x;
    m_prev_angle.y = m_initial_angle.y;
    m_prev_angle.z = m_initial_angle.z;
    m_curr_path_node = 0;
    m_horz_speed = m_path_speed;
    if (waits_for_rider())
        set_state(PATH_LIFT_STATE_WAIT);
    else
        set_state(PATH_LIFT_STATE_PATH);
}

void dPathLiftActor_c::render_path_models()
{
    if (shows_path_dots() == 0)
        return;
    if (m_state == PATH_LIFT_STATE_FALL)
        return;
    for (int i = 0; i < PATH_LIFT_NUM_MODELS; i++) {
        VecFx32 local = s_path_model_scale;
        m_models[i].render(&local);
    }
}

void dPathLiftActor_c::update_path_models()
{
    int idx;
    int found;
    int i;
    int model_node;
    FxVec3 node;
    int one;

    if (shows_path_dots() == 0)
        return;

    found = 0;
    idx = m_curr_path_node;
    i = found;
    one = 1;

    for (; i < PATH_LIFT_NUM_MODELS; i++) {
        node.x = 0;
        node.y = 0;
        node.z = 0;

        if (i == 0) {
            if (idx < (int)m_path.count_points() && idx >= 0) {
                FxVec3 diff;
                m_path.get_node(node, idx);
                vec3_sub(&diff, &node, &m_pos);
                if (VEC_Mag(&diff) < FX32_CONST(200)) {
                    if (found == 0) {
                        found = one;
                        idx += 1;
                    }
                }
            }
        }

        model_node = i * m_path_direction + idx;
        if (m_path.is_looping()) {
            if (model_node >= (int)m_path.count_points()) {
                model_node -= m_path.count_points();
            }
            if (model_node < 0) {
                model_node += m_path.count_points();
            }
        } else if (model_node >= (int)m_path.count_points()) {
            continue;
        }
        if (model_node < (int)m_path.count_points() && model_node >= 0) {
            m_path.get_node(node, model_node);
            m_models[i].mat4x3.t.x = node.x >> 3;
            m_models[i].mat4x3.t.y = node.y >> 3;
            m_models[i].mat4x3.t.z = node.z >> 3;
        }
    }
}

int dPathLiftActor_c::has_nonzero_angle_z() const
{
    return m_angle.z != 0;
}

int dPathLiftActor_c::falls_at_path_end() const
{
    return (unsigned char)((create_param >> 0xa) & PATHLIFT_MODE_MASK) == 1;
}

int dPathLiftActor_c::shows_path_dots() const
{
    return (unsigned char)((create_param >> 0xc) & PATHLIFT_MODE_MASK) == 1;
}

int dPathLiftActor_c::returns_when_left() const
{
    return (unsigned char)((create_param >> 8) & PATHLIFT_MODE_MASK) == PATHLIFT_RETURNS_WHEN_LEFT;
}

int dPathLiftActor_c::waits_for_rider() const
{
    unsigned char v = (create_param >> 8) & PATHLIFT_MODE_MASK;
    int r = 1;
    if (v == 1)
        return r;
    if (v != PATHLIFT_RETURNS_WHEN_LEFT)
        r = 0;
    return r;
}

int dPathLiftActor_c::respawns_after_fall() const
{
    u8 respawn = m_respawn_after_fall;
    return respawn != 0;
}

void dPathLiftActor_c::after_clsn(int)
{
    if (waits_for_rider() != 0 && m_state == PATH_LIFT_STATE_WAIT
        && dec_if_above0_byte(&m_trigger_delay) == 0) {
        if (is_actor_id(this, PATH_LIFT_ACTOR_ID_PATH_LIFT))
            play_bank3_sound_at_position(NCS_SE_SCT_PATHLIFT_START, &m_cam_space_pos);
        set_state(PATH_LIFT_STATE_PATH);
    }
    m_after_clsn_ran = 1;
}

void on_path_lift_stood_on(dBgW* collider, dActor_c* lift, dActor_c* rider)
{
    static_cast<dPathLiftActor_c*>(lift)->after_clsn((int)rider);
}

VecFx32 s_path_model_scale = { 0x2000, 0x2000, 0x2000 };

static char s_wait_name[8] = "WAIT";
static char s_path_name[8] = "PATH";
static char s_fall_name[8] = "FALL";

PathLiftState s_path_lift_states[PATH_LIFT_NUM_STATES] = {
    { &dPathLiftActor_c::state_wait_init, &dPathLiftActor_c::state_wait, s_wait_name },
    { &dPathLiftActor_c::state_path_init, &dPathLiftActor_c::state_path, s_path_name },
    { &dPathLiftActor_c::state_fall_init, &dPathLiftActor_c::state_fall, s_fall_name },
};
