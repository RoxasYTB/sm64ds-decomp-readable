enum DaSharkCAssetId {
    ASSET_HOJIRO_BMD = 0x0325,
    ASSET_HOJIRO_SWIM_BCA = 0x0326
};

#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/enemy/shark.h"
#include "engine/path/path_cursor.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define SHARK_HURT_DAMAGE 3

#define SHARK_PATH_ID_PARAM_MASK 0xff

#define SHARK_POS_SHIFT 3
#define SHARK_LAST_SWING_PHASE 2
#define SHARK_SWING_PHASE_MINUS_Z 2
#define SHARK_TURN_STEP_Y 0x180
#define SHARK_TURN_STEP_X 0x40

#define ACTOR_PLAYER 191

void play_bank3_sound_at_position(unsigned int, const FxVec3*);

typedef daShark_c::state_fn SharkFn;

struct SharkState {
    SharkFn enter;
    SharkFn update;
};

union SharkFreeState {
    int (*fn)(daShark_c*);
    SharkFn pmf;
};

extern SharkFreeState s_init_state_swim_pmf;
extern SharkFreeState s_state_swim_pmf;

struct SharkStateTable {
    SharkFn slots[2];
    u8 tail_fill[4];

    SharkStateTable()
    {
        slots[0] = s_init_state_swim_pmf.pmf;
        slots[1] = s_state_swim_pmf.pmf;
    }
};

extern ModelFileRef g_hojiro_model_file;
extern AnimationFileRef g_hojiro_swim_animation_file;
extern SharkStateTable s_shark_states;

daShark_c::~daShark_c()
{ }

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

void daShark_c::check_player_hit()
{
    FxVec3 offset;
    FxVec3 pos;
    m_swing_phase += 1;
    if (m_swing_phase > SHARK_LAST_SWING_PHASE)
        m_swing_phase = 0;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    if (m_swing_phase == 1)
        offset.z = FX32_CONST(140);
    else if (m_swing_phase == SHARK_SWING_PHASE_MINUS_Z)
        offset.z = -FX32_CONST(140);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, 0);
    MTX_MultVec43(&offset, &g_scratch_mtx, &m_clsn_offset);
    md_cc_ac_pos_c.set_pos_relative_to_actor(m_clsn_offset);
    if (md_cc_ac_pos_c.other_owner == 0)
        return;
    dActor_c* hit = dActor_c::find_with_id(md_cc_ac_pos_c.other_owner);
    {
        if (!is_player_actor(hit))
            return;
    }
    if (((daPly_c*)hit)->m_is_vanish)
        return;
    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    ((daPly_c*)hit)->hurt(pos, SHARK_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
}

int daShark_c::state_swim(daShark_c* self)
{
    if ((u16)(self->m_anm_model.curr_frame >> 12) == 0)
        play_bank3_sound_at_position(NCS_SE_SCT_FISH, &self->m_cam_space_pos);
    self->m_anm_model.speed = FX32_ONE;
    self->m_anm_model.advance();
    self->check_player_hit();
    return 1;
}

int daShark_c::init_state_swim(daShark_c* self)
{
    self->m_anm_model.set_anim((BCAFile*)g_hojiro_swim_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daShark_c::set_state(state_fn* state)
{
    state_fn* enter;

    m_state = state;
    enter = m_state;
    if (*enter == 0)
        return 1;
    return (this->*(*enter))();
}

void daShark_c::update_model_matrix()
{
    FxVec3 pos;

    vec3_asr(&pos, &m_pos, SHARK_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, pos.x, pos.y, pos.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3 = g_scratch_mtx;
}

int daShark_c::cleanup_resources()
{
    g_hojiro_model_file.release();
    g_hojiro_swim_animation_file.release();
    return 1;
}

void daShark_c::on_pending_destroy()
{ }

int daShark_c::render()
{
    m_anm_model.render((const FxVec3*)0);
    return 1;
}

int daShark_c::behavior()
{
    dec_if_above0_short(&m_state_timer);
    {
        SharkState* state = (SharkState*)m_state;
        if (state->update != 0)
            (this->*(state->update))();
    }
    {
        PathRef path;
        FxVec3 node;
        FxVec3 difference;
        FxVec3 velocity;
        int distance;

        path.from_id(mPathID);
        path.get_node(node, m_path_node_idx);
        vec3_sub(&difference, &m_pos, &node);
        distance = VEC_Mag(&difference);
        if (distance == 0 || distance <= FX32_CONST(600)) {
            m_path_node_idx++;
            if (m_path_node_idx >= m_path_node_count)
                m_path_node_idx = 0;
        }
        approach_linear(m_prev_angle.y, vec3_horz_angle(&m_pos, &node), SHARK_TURN_STEP_Y);
        approach_linear(m_prev_angle.x, vec3_vert_angle(&m_pos, &node), SHARK_TURN_STEP_X);
        m_angle.x = m_prev_angle.x;
        m_angle.y = m_prev_angle.y;
        m_angle.z = m_prev_angle.z;
        velocity.y = velocity.x = velocity.z = 0;
        velocity.z = FX32_CONST(20);
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_prev_angle.y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_prev_angle.x);
        MTX_MultVec43(&velocity, &g_scratch_mtx, &m_speed);
    }
    {
        int speed = m_speed.y + m_vert_accel;
        int terminal_velocity = m_terminal_velocity;
        int kept = m_speed.z;
        if (speed >= terminal_velocity)
            terminal_velocity = speed;
        m_speed.y = terminal_velocity;
        m_speed.z = kept;
    }
    update_pos_with_only_speed(&md_cc_ac_pos_c);
    update_model_matrix();
    md_cc_ac_pos_c.clear();
    {
        daPly_c* player = closest_player();
        if (player != 0 && player->m_is_vanish == 0)
            md_cc_ac_pos_c.refresh_frame();
    }
    return 1;
}

int daShark_c::init_resources()
{
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_hojiro_model_file), 1, -1);
    dExtFrameCtrl_c::load_file(g_hojiro_swim_animation_file);
    mPathID = param1 & SHARK_PATH_ID_PARAM_MASK;
    if (mPathID < 0)
        mPathID = 0;
    {
        PathRef path;
        path.from_id(mPathID);
        m_path_node_count = path.count_points();
    }
    m_terminal_velocity = -FX32_CONST(60);
    m_clsn_offset.x = 0;
    m_clsn_offset.y = 0;
    m_clsn_offset.z = 0;
    md_cc_ac_pos_c.init(
            this, m_clsn_offset, FX32_CONST(66), FX32_CONST(110), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0
    );
    {
        PathRef path;
        path.from_id(mPathID);
        m_path_node_idx = 1;
        path.get_node(m_pos, m_path_node_idx);
    }
    set_state(s_shark_states.slots);
    return 1;
}

daShark_c* da_shark_c_class_init()
{
    return new daShark_c();
}

ModelFileRef g_hojiro_model_file(ASSET_HOJIRO_BMD);
AnimationFileRef g_hojiro_swim_animation_file(ASSET_HOJIRO_SWIM_BCA);

SharkFreeState s_init_state_swim_pmf = { &daShark_c::init_state_swim };
SharkFreeState s_state_swim_pmf = { &daShark_c::state_swim };

SharkStateTable s_shark_states;
