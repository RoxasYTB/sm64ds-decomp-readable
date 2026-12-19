#pragma defer_codegen off

#include "game/game_decls.h"
#include "game/actors/object/manta_ray.h"
#include "game/game_mode.h"
#include "game/actors/object/water_ring.h"
#include "engine/path/path_cursor.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define MANTA_PATH_ID_PARAM_MASK 0xff
#define MANTA_STAR_ID_PARAM_SHIFT 12
#define MANTA_STAR_ID_PARAM_MASK 15

#define MANTA_POS_SHIFT 3
#define MANTA_YAW_STEP 0x60
#define MANTA_PITCH_STEP 0x40
#define MANTA_FALL_NODE 3
#define MANTA_FALL_PITCH (-0xcfd)
#define MANTA_FALL_YAW 0xb50

struct MantaState {
    int (daManta_c::*m_init_slot)();
    int (daManta_c::*execute)();
};

enum {
    MANTA_MODEL_FILE = 0x39d,
    MANTA_SWIM_ANIMATION_FILE = 0x39e,
    MANTA_STAR = 0xb2,
    MANTA_PLAYER = 0xbf,
    MANTA_WATER_RING = 0xf4,
    MANTA_RING_GOAL = 5,
    MANTA_RING_SLOTS = 20,
    MANTA_RING_INTERVAL = 39,
    MANTA_STAR_WAIT = 30,
    MANTA_STAR_SPAWNED = 10,
    MANTA_COLLECT_JINGLE = 0x25,
    MANTA_NODE_REACH = 0x258000,
    MANTA_FORWARD = 0xa000,
    MANTA_STAR_FLAG = 0x40
};

extern ModelFileRef g_manta_model_file;
extern ModelFileRef g_w_ring_model_file;
extern ModelFileRef g_number_model_file;
extern AnimationFileRef g_manta_swim_animation_file;
extern unsigned char g_game_mode;

extern MantaState s_swim_state;

struct MantaCylinderOffset {
    fx32 x, y, z;
};
extern MantaCylinderOffset s_manta_hurt_offset;

daManta_c::~daManta_c()
{ }

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == MANTA_PLAYER;
}

void daManta_c::hurt_touching_player()
{
    FxVec3 offset;
    offset.x = s_manta_hurt_offset.x;
    offset.y = s_manta_hurt_offset.y;
    offset.z = s_manta_hurt_offset.z;
    md_cc_ac_pos_c.set_pos_relative_to_actor(offset);
    unsigned int id = md_cc_ac_pos_c.other_owner;
    if (id == 0)
        return;
    dActor_c* actor = dActor_c::find_with_id(id);
    if (!is_player_actor(actor))
        return;
    {
        FxVec3 hit;
        hit.x = m_pos.x;
        hit.y = m_pos.y;
        hit.z = m_pos.z;
        ((daPly_c*)actor)->hurt(hit, 1, FX32_CONST(12), 1, 0, 1);
    }
}

int daManta_c::execute_swim()
{
    dActor_c* spawned;
    FxVec3 num1;
    FxVec3 num2;

    m_anm_model.advance();
    hurt_touching_player();

    if (m_ring_count < MANTA_RING_GOAL) {
        if (m_state_timer == 0) {
            spawned = dActor_c::spawn(MANTA_WATER_RING, 1, m_ring_pos, &m_angle, m_area_id, -1);
            if (spawned != 0) {
                m_ring_i_ds[m_ring_write] = spawned->unique_id;
                m_ring_write += 1;
                if (m_ring_write >= MANTA_RING_SLOTS)
                    m_ring_write = 0;
                ((daWater_Ring_c*)spawned)->m_spawner = this;
            }
            m_state_timer = MANTA_RING_INTERVAL;
        }

        if (m_hit_ring != 0) {
            if (m_ring_count == 0) {
                int i;
                int key = m_hit_ring->unique_id;
                for (i = 0; i < MANTA_RING_SLOTS; i++) {
                    int slot = m_ring_i_ds[i];
                    if (slot == key) {
                        m_ring_read = i;
                        m_ring_count += 1;
                        sound_play_bank2_2_d(MANTA_COLLECT_JINGLE);
                        num1 = m_hit_ring->m_pos;
                        spawn_number(num1, m_ring_count, 0, 0, 0);
                        m_hit_ring = 0;
                        return 1;
                    }
                }
            } else {
                m_ring_read += 1;
                if (m_ring_read >= MANTA_RING_SLOTS)
                    m_ring_read = 0;

                int slot = m_ring_read;
                int ring_id = (int)m_hit_ring;
                s32* ids = m_ring_i_ds;
                ring_id = ((dActor_c*)ring_id)->unique_id;
                slot = ids[slot];
                if (slot == ring_id) {
                    m_ring_count += 1;
                    sound_play_bank2_2_d(MANTA_COLLECT_JINGLE);
                    num2 = m_hit_ring->m_pos;
                    spawn_number(num2, m_ring_count, 0, 0, 0);
                    m_hit_ring = 0;
                    return 1;
                }
            }
            m_ring_count = 0;
            m_ring_read = 0;
            m_hit_ring = 0;
        }
    }

    if (m_ring_count == MANTA_RING_GOAL) {
        m_star_delay += 1;
        if (m_star_delay > MANTA_STAR_WAIT) {
            dActor_c::spawn(MANTA_STAR, mStarID | MANTA_STAR_FLAG, m_pos, &m_angle, m_area_id, -1);
            m_ring_count = MANTA_STAR_SPAWNED;
        }
    }
    return 1;
}

int daManta_c::enter_swim()
{
    m_anm_model.set_anim((BCAFile*)g_manta_swim_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_hit_ring = 0;
    m_ring_write = 0;
    m_ring_read = 0;
    m_anm_model.speed = FX32_ONE;
    int i;
    for (i = 0; i < MANTA_RING_SLOTS; i++)
        m_ring_i_ds[i] = 0;
    return 1;
}

int daManta_c::change_state(MantaState* state)
{
    m_state = state;
    MantaState* current = m_state;
    if (current->m_init_slot == 0)
        return 1;
    return (this->*(current->m_init_slot))();
}

void daManta_c::update_model_and_ring_pos()
{
    FxVec3 scaled;
    vec3_asr(&scaled, &m_pos, MANTA_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, scaled.x, scaled.y, scaled.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3 = g_scratch_mtx;
    m_ring_pos.x = 0;
    m_ring_pos.y = 0;
    m_ring_pos.z = 0;
    g_scratch_mtx = m_anm_model.mat4x3;
    MTX_Concat43(&m_anm_model.data.transforms[3], &g_scratch_mtx, &g_scratch_mtx);
    m_ring_pos.x = g_scratch_mtx.t.x;
    m_ring_pos.y = g_scratch_mtx.t.y;
    m_ring_pos.z = g_scratch_mtx.t.z;
    m_ring_pos.x <<= 3;
    m_ring_pos.y <<= 3;
    m_ring_pos.z <<= 3;
}

int daManta_c::cleanup_resources()
{
    g_manta_model_file.release();
    g_w_ring_model_file.release();
    g_number_model_file.release();
    g_manta_swim_animation_file.release();
    return 1;
}

void daManta_c::on_pending_destroy()
{ }

int daManta_c::render()
{
    m_anm_model.render(0);
    return 1;
}

int daManta_c::behavior()
{
    dec_if_above0_short(&m_state_timer);
    {
        MantaState* state = m_state;
        if (state->execute != 0)
            (this->*(state->execute))();
    }
    {
        PathRef path;
        FxVec3 node;
        FxVec3 diff;
        FxVec3 forward;
        int len;

        path.from_id(mPathID);
        path.get_node(node, m_path_node);
        vec3_sub(&diff, &m_pos, &node);
        len = VEC_Mag(&diff);
        if (len == 0 || len <= MANTA_NODE_REACH) {
            m_path_node++;
            if (m_path_node >= m_num_nodes)
                m_path_node = 0;
        }
        approach_linear(m_prev_angle.y, vec3_horz_angle(&m_pos, &node), MANTA_YAW_STEP);
        approach_linear(m_prev_angle.x, vec3_vert_angle(&m_pos, &node), MANTA_PITCH_STEP);
        m_angle.x = m_prev_angle.x;
        m_angle.y = m_prev_angle.y;
        m_angle.z = m_prev_angle.z;
        forward.y = forward.x = forward.z = 0;
        forward.z = MANTA_FORWARD;
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_prev_angle.y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_prev_angle.x);
        MTX_MultVec43(&forward, &g_scratch_mtx, &m_speed);
    }
    {
        int speed = m_speed.y + m_vert_accel;
        int clamped = m_terminal_velocity;
        int keep0ac = m_speed.z;
        if (speed >= clamped)
            clamped = speed;
        m_speed.y = clamped;
        m_speed.z = keep0ac;
    }
    update_pos_with_only_speed(&md_cc_ac_pos_c);
    update_model_and_ring_pos();
    md_cc_ac_pos_c.clear();
    md_cc_ac_pos_c.refresh_frame();
    return 1;
}

static inline int is_game_mode(int mode)
{
    return g_game_mode == mode;
}

int daManta_c::init_resources()
{
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_manta_model_file), 1, -1);
    dExtSimpleModel_c::load_file(g_w_ring_model_file);
    dExtSimpleModel_c::load_file(g_number_model_file);
    dExtFrameCtrl_c::load_file(g_manta_swim_animation_file);

    mPathID = param1 & MANTA_PATH_ID_PARAM_MASK;
    mStarID = (param1 >> MANTA_STAR_ID_PARAM_SHIFT) & MANTA_STAR_ID_PARAM_MASK;
    if (mPathID < 0)
        mPathID = 0;

    {
        PathRef path;
        path.from_id(mPathID);
        m_num_nodes = path.count_points();
    }

    m_terminal_velocity = -FX32_CONST(60);

    {
        FxVec3 offset;
        offset.x = s_manta_hurt_offset.x;
        offset.y = s_manta_hurt_offset.y;
        offset.z = s_manta_hurt_offset.z;
        md_cc_ac_pos_c.init(
                this, offset, FX32_CONST(336), FX32_CONST(200), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0
        );
    }

    {
        PathRef path;
        path.from_id(mPathID);
        m_path_node = 1;
        path.get_node(m_pos, m_path_node);
    }

    {
        if (is_game_mode(GAME_MODE_CASTLE_FALL)) {
            m_path_node = MANTA_FALL_NODE;
            m_prev_angle.x = MANTA_FALL_PITCH;
            m_prev_angle.y = MANTA_FALL_YAW;
            m_prev_angle.z = 0;
            m_pos.x = -FX32_CONST(8264);
            m_pos.y = -FX32_CONST(1800);
            m_pos.z = FX32_CONST(666);
            m_flags = 0;
        }
    }

    change_state(&s_swim_state);
    return 1;
}

daManta_c* da_manta_c_class_init()
{
    return new daManta_c();
}

ModelFileRef g_manta_model_file(MANTA_MODEL_FILE);
AnimationFileRef g_manta_swim_animation_file(MANTA_SWIM_ANIMATION_FILE);
MantaState s_swim_state = {
    &daManta_c::enter_swim,
    &daManta_c::execute_swim,
};

MantaCylinderOffset s_manta_hurt_offset = { 0, -0x3c000, 0x50000 };
