enum DaOnmsCAssetId {
    ASSET_ONIMASU_BMD = 0x03c9,
    ASSET_ONIMASU_KCL = 0x03ca
};

#pragma defer_codegen off

#include "game/actors/enemy/tox_box.h"
#include "game/player/player_actor.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define ONMS_STATE_SIT_STILL_STATE_TIMER_FRAMES_LIMIT 20
#define ONMS_ROLL_STATE_TIMER_FRAMES_LIMIT 7

#define ONMS_MOVE_KIND_PARAM_MASK 3

#define ONMS_POS_SHIFT 3
#define ONMS_BOUNCE_SOUND_TYPE 8
#define ONMS_ORIENT_X_MASK 3
#define ONMS_ORIENT_Y_MASK 0xc
#define ONMS_ORIENT_Z_MASK 0x30
#define ONMS_ORIENT_Z_ODD 0x10
#define ONMS_ORIENT_Z_HIGH 0x20
#define ONMS_ORIENT_FLAT_SUM_MASK 0xf
#define ONMS_QUARTER_MASK 3
#define ONMS_BOB_AMPLITUDE 0x6793a
#define ONMS_HOW_PUNCH 0
#define ONMS_HOW_KICK 1
#define ONMS_HOW_BUMP 2
#define ONMS_PLAYER_CHAR_MASK 3
#define ONMS_PROFILE_FLAG_BIT25 0x2000000
#define ONMS_PARAM_PATH_ID_MASK 0xf

#define ONMS_VULN_FLAGS (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_ENEMY | DCC_PLAYER)

#define ACTOR_PLAYER 191

enum {
    DIR_LAND = 0,
    DIR_WAIT = 1,
    DIR_ROLL_POS_Z = 2,
    DIR_ROLL_NEG_Z = 3,
    DIR_ROLL_NEG_X = 4,
    DIR_ROLL_POS_X = 5,
    DIR_KNOCKED = 6,
    DIR_BOUNCE = 7,
    DIR_SINK = 8
};

enum {
    MOVE_ALONG_PATH = 3
};

const s32 daOnms_c::s_launch_horz_speed[3] = { 0x3c000, 0x3c000, 0xc000 };
const s32 daOnms_c::s_launch_vert_speed[3] = { 0x7c000, 0x7c000, 0x8c000 };

const s8 daOnms_c::s_bank_axis[64] = {
    2, 1,  -3, -2, 0,  1,  0,  -2, 2, 1, -3, -2, 0,  1,  0,  -2, 2, 1,  -3, -2, 0,  1,
    0, -2, 2,  1,  -3, -2, 0,  1,  0, 0, 2,  1,  -3, -2, 0,  1,  0, -2, 2,  1,  -3, -2,
    0, 1,  0,  -2, 2,  1,  -3, -2, 0, 1, 0,  -2, 2,  1,  -3, -2, 0, 0,  0,  -2,
};

typedef void (daOnms_c::*da_onms_c_state)();
struct DaOnmsCStateEntry {
    da_onms_c_state state;
};

#define ActorPos(actor) (&(actor)->m_pos)
#define cam_pos(actor)   (&(actor)->m_cam_space_pos)

extern ModelFileRef g_onimasu_model_file;
extern CollisionFileRef g_onimasu_collision_file;
extern DaOnmsCStateEntry s_onms_states[9];

void play_bank3_sound_at_position(unsigned int id, const FxVec3* v);
extern "C" void
hold_d_a_onms(dBgW_KcMbg* self, KCLFile* file, const Mat4x3* mat, int scale, short ang_y, void* clps);
char s_onimasu_clps_block[16] = {
    0x43, 0x4c, 0x50, 0x53, 0x08, 0x00, 0x01, 0x00, 0xc4, 0x0f, 0x00, 0x01, 0xff, 0x00, 0x00, 0x00,
};

s32 s_move_sequence1[35] = {
    2, 0, 2, 0, 5, 0, 5, 0, 5, 0, 1, 4, 0, 4, 0, 4, 0, 3, 0, 3, 0, 4, 0, 3, 0, 3, 0, 1, 2, 0, 2, 0, 5, 0, -1,
};
s32 s_move_sequence2[36] = {
    2, 0, 2, 0, 2, 0, 2, 0, 2, 0, 1, 3, 0, 3, 0, 3, 0, 3,
    0, 3, 0, 5, 0, 1, 4, 0, 4, 0, 3, 0, 1, 2, 0, 5, 0, -1,
};
s32 s_move_sequence0[52] = {
    2, 0, 2, 0, 4, 0, 4, 0, 3, 0, 3, 0, 4, 0, 4, 0, 3, 0, 1, 2, 0, 2, 0, 2, 0, 1,
    3, 0, 3, 0, 5, 0, 5, 0, 2, 0, 2, 0, 5, 0, 5, 0, 3, 0, 3, 0, 3, 0, 1, 2, 0, -1,
};
s32* s_move_sequences[3] = {
    s_move_sequence0,
    s_move_sequence1,
    s_move_sequence2,
};
extern union Mat4x3 g_scratch_mtx;

daOnms_c::~daOnms_c()
{ }

void daOnms_c::state_sink()
{
    m_pos.y -= FX32_CONST(5);
    if (m_pos.y < m_rest_pos.y - FX32_CONST(1000))
        mark_for_destruction();
}

int daOnms_c::state_bounce()
{
    FxVec3 dust_pos;
    FxVec3 eq;
    FxVec3 dust;

    daPly_c* player = closest_player();
    if (player != 0) {
        if ((player)->is_tornado_spinning() != 0) {
            md_cc_ac_pos_c.vuln_flags |= DCC_PLAYER;
            md_cc_ac_pos_c.flags |= DCC_CHAR_PROJECTILE;
        } else {
            md_cc_ac_pos_c.vuln_flags &= ~DCC_PLAYER;
            md_cc_ac_pos_c.flags &= ~DCC_CHAR_PROJECTILE;
        }
    }

    m_angle.x += m_tumble_vel_x;
    m_angle.y += m_tumble_vel_y;
    m_angle.z += m_tumble_vel_z;

    int v = m_vert_accel;
    if (v == 0)
        return v;

    update_pos(0);
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    int g = m_with_mesh_clsn.is_on_ground();
    if (g == 0)
        return g;

    m_tumble_vel_x = m_tumble_vel_y = m_tumble_vel_z = 0;
    m_horz_speed = 0;
    m_speed.y = 0;

    eq.x = m_pos.x;
    eq.y = m_pos.y;
    eq.z = m_pos.z;
    earthquake(eq, FX32_CONST(1500));
    play_bank3_sound_at_position(NCS_SE_SCT_METALBOX_ROLL, cam_pos(this));

    dust_pos.x = m_pos.x;
    dust_pos.y = m_pos.y;
    dust_pos.z = m_pos.z;
    dust_pos.y -= FX32_CONST(120);
    dust = dust_pos;
    landing_dust_at(dust, 1);

    m_vert_accel = 0;
    return 0;
}

void daOnms_c::state_knocked()
{
    FxVec3 saved;
    FxVec3 v1;
    FxVec3 v2;

    m_angle.x += m_tumble_vel_x;
    m_angle.y += m_tumble_vel_y;
    m_angle.z += m_tumble_vel_z;

    update_pos(0);

    saved.x = m_pos.x;
    saved.y = m_pos.y;
    saved.z = m_pos.z;
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);

    if (m_with_mesh_clsn.is_on_wall() != 0) {
        triple_poof_dust();
        mark_for_destruction();
        Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, *cam_pos(this));
        return;
    }

    if (m_with_mesh_clsn.is_on_ground() == 0)
        return;

    m_rest_pos.y = m_pos.y;

    dBgPi* floor = m_with_mesh_clsn.get_floor_result();

    if (floor->surface.clps.get_surface_type() == SURFACE_TYPE_QUICKSAND_SINK) {
        m_move_dir = DIR_SINK;
        m_horz_speed = 0;
        m_speed.y = 0;
        play_bank3_sound_at_position(NCS_SE_SCT_ONM_LAND, cam_pos(this));
    } else if (floor->surface.clps.get_sound_type() == ONMS_BOUNCE_SOUND_TYPE) {
        dActor_c* o;
        int* p;
        m_move_dir = DIR_BOUNCE;
        m_with_mesh_clsn.set_radius(FX32_CONST(120));
        o = m_player_actor;
        p = &o->m_pos.x;
        v1.x = p[0];
        v1.y = p[1];
        v1.z = p[2];
        earthquake(v1, FX32_CONST(4088));
        m_pos.x = saved.x;
        m_pos.y = saved.y;
        m_pos.z = saved.z;
        play_bank3_sound_at_position(NCS_SE_SCT_ONM_LAND, cam_pos(this));
    } else {
        dActor_c* o;
        int* p;
        triple_poof_dust();
        ParticleFx::EffectSystem::new_simple(PTCL_TUMBLE_BOX_BREAK, m_pos.x, m_pos.y, m_pos.z);
        mark_for_destruction();
        o = m_player_actor;
        p = &o->m_pos.x;
        v2.x = p[0];
        v2.y = p[1];
        v2.z = p[2];
        earthquake(v2, FX32_CONST(4088));
        Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, *cam_pos(this));
    }
    m_player_actor = 0;
}

void daOnms_c::next_path_node()
{
    FxVec3 old;

    old = m_path_node;
    m_path_node_index++;
    if (m_path_node_index >= m_path_node_count)
        m_path_node_index = 0;
    m_path_ptr.get_node(m_path_node, m_path_node_index);
    if (m_path_node.x == old.x && m_path_node.z == old.z) {
        m_move_dir = DIR_WAIT;
        return;
    }
    u16 a = vec3_horz_angle(&old, &m_path_node);
    if (a >= DEG(45) && a < DEG(135))
        m_move_dir = DIR_ROLL_POS_X;
    else if (a >= DEG(135) && a < DEG(225))
        m_move_dir = DIR_ROLL_NEG_Z;
    else if (a >= DEG(225) && a < DEG(315))
        m_move_dir = DIR_ROLL_NEG_X;
    else
        m_move_dir = DIR_ROLL_POS_Z;
}

void daOnms_c::next_move()
{
    if (m_move_kind == MOVE_ALONG_PATH) {
        next_path_node();
    } else {
        m_move_seq_index++;
        s32* seq = m_move_seq;
        int v = seq[m_move_seq_index];
        if (v != -1) {
            m_move_dir = v;
        } else {
            m_move_dir = seq[0];
            m_move_seq_index = 0;
        }
    }
    m_orient_bits = (m_prev_angle.x >> 0xe) & ONMS_ORIENT_X_MASK;
    m_orient_bits |= (m_prev_angle.y >> 0xc) & ONMS_ORIENT_Y_MASK;
    m_orient_bits |= (m_prev_angle.z >> 0xa) & ONMS_ORIENT_Z_MASK;
}

void daOnms_c::state_sit_still()
{
    m_tumbling = 0;
    if (m_state_timer == ONMS_STATE_SIT_STILL_STATE_TIMER_FRAMES_LIMIT)
        next_move();
    check_player_hit();
}

void daOnms_c::state_land()
{
    m_horz_speed = 0;
    if (!m_state_timer) {
        FxVec3 v;
        v.x = m_pos.x;
        v.y = m_pos.y;
        v.z = m_pos.z;
        earthquake(v, FX32_CONST(2144));
        play_bank3_sound_at_position(NCS_SE_SCT_METALBOX_ROLL, cam_pos(this));
    }
    m_pos.y = m_rest_pos.y + FX32_CONST(3);
    state_sit_still();
}

void daOnms_c::state_roll_pos_x()
{
    roll_over(0, FX32_CONST(62.5), 0, -DEG(11.25));
}

void daOnms_c::state_roll_neg_x()
{
    roll_over(0, -FX32_CONST(62.5), 0, DEG(11.25));
}

void daOnms_c::state_roll_neg_z()
{
    roll_over(-FX32_CONST(62.5), 0, -DEG(11.25), 0);
}

void daOnms_c::state_roll_pos_z()
{
    roll_over(FX32_CONST(62.5), 0, DEG(11.25), 0);
}

void daOnms_c::roll_over(s32 step_z, s32 step_x, s32 pitch, s16 bank)
{
    int idx;
    int y;
    s16 mv;
    s16* ang;

    {
        s16 t = ((m_state_timer + 1) << 12);
        idx = (u16)t >> 4;
    }
    y = m_rest_pos.y + FX32_CONST(3);
    mv = FX_SinIdx(idx);
    m_pos.y = y + ((mv * ONMS_BOB_AMPLITUDE) >> 12);

    m_pos.x += step_x;
    ang = &m_angle.x;
    m_pos.z += step_z;

    if (pitch) {
        u8 f = m_orient_bits;
        if ((f & ONMS_ORIENT_Z_ODD) != 0) {
            if ((f & ONMS_ORIENT_Z_HIGH) != 0)
                m_angle.y += pitch;
            else
                m_angle.y -= pitch;
        } else {
            if ((f & ONMS_ORIENT_Z_HIGH) != 0)
                m_angle.x -= pitch;
            else
                m_angle.x += pitch;
        }
    } else {
        u8 f = m_orient_bits;
        s8 k = s_bank_axis[f];
        if (k < 0) {
            s16* p = ang - (k + 1);
            *p = (*p - bank);
        } else {
            s16 t = ang[k];
            ang[k] = (t + bank);
        }
    }

    if (m_state_timer != ONMS_ROLL_STATE_TIMER_FRAMES_LIMIT)
        return;

    m_prev_angle.x += m_angle.x;
    m_prev_angle.y += m_angle.y;
    m_prev_angle.z += m_angle.z;

    if (m_move_kind == MOVE_ALONG_PATH)
        m_move_dir = DIR_LAND;
    else
        next_move();
    m_roll_done = 1;
}

void daOnms_c::launch(dActor_c* player, u32 how)
{
    u8 f = m_orient_bits;
    int t = (f & ONMS_ORIENT_FLAT_SUM_MASK) + ((f >> 4) & ONMS_QUARTER_MASK);
    if ((t & ONMS_QUARTER_MASK) != 0)
        return;
    if ((player->create_param & ONMS_PLAYER_CHAR_MASK) != PLAYER_CHAR_WARIO)
        return;
    if (vec3_horz_dist(ActorPos(this), ActorPos(player)) >= FX32_CONST(210))
        return;
    play_bank3_sound_at_position(NCS_SE_SCT_ONM_JUMP, cam_pos(this));
    m_move_dir = DIR_KNOCKED;
    m_vert_accel = -FX32_CONST(12);
    m_terminal_velocity = -FX32_CONST(72);
    m_speed.y = s_launch_vert_speed[how];
    m_horz_speed = s_launch_horz_speed[how];
    if (how < ONMS_HOW_BUMP)
        m_prev_angle.y = player->m_angle.y;
    else
        m_prev_angle.y = vec3_horz_angle(ActorPos(player), ActorPos(this));

    unsigned n = ((u16)m_prev_angle.y) >> 4;
    m_tumble_vel_x = (FX_CosIdx(n) >> 2);
    m_tumble_vel_y = 0;
    m_tumble_vel_z = ((-FX_SinIdx(n)) >> 2);
    m_flags &= ~ONMS_PROFILE_FLAG_BIT25;
    md_cc_ac_pos_c.radius = FX32_CONST(425);
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

void daOnms_c::check_player_hit()
{
    unsigned int id = md_cc_ac_pos_c.other_owner;
    if (id == 0)
        return;
    dActor_c* o = dActor_c::find_with_id(id);
    if (o == 0)
        return;

    if (!is_player_actor(o))
        return;
    int f = md_cc_ac_pos_c.hit_flags;
    daPly_c* player = (daPly_c*)o;
    if (f & DCC_PUNCH) {
        launch(o, ONMS_HOW_PUNCH);
    } else if (f & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK)) {
        launch(o, ONMS_HOW_KICK);
    } else if (bumped_underneath_by_player(*player) != 0) {
        if (o->m_pos.y > m_pos.y - FX32_CONST(100))
            launch(o, ONMS_HOW_BUMP);
    }
    m_player_actor = o;
}

void daOnms_c::sync_collider_to_model()
{
    m_clsn_mat = m_model.mat4x3;
    m_clsn_mat.t.x = m_pos.x;
    m_clsn_mat.t.y = m_pos.y;
    m_clsn_mat.t.z = m_pos.z;
    m_mesh_collider.transform(m_clsn_mat, m_angle.y);
}

void daOnms_c::update_model_mtx()
{
    if (m_tumbling != 0) {
        g_scratch_mtx = m_base_mtx;
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
        matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_angle.z);
        matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
        m_model.mat4x3 = g_scratch_mtx;
        m_model.mat4x3.t.x = m_pos.x >> 3;
        m_model.mat4x3.t.y = m_pos.y >> 3;
        m_model.mat4x3.t.z = m_pos.z >> 3;
    } else {
        m_model.mat4x3 = m_base_mtx;
    }
}

int daOnms_c::cleanup_resources()
{
    g_onimasu_model_file.release();
    g_onimasu_collision_file.release();
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    return 1;
}

int daOnms_c::render()
{
    m_model.render(0);
    return 1;
}

int daOnms_c::behavior()
{
    m_tumbling = 1;
    m_roll_done = 0;

    s32 old_state = m_move_dir;
    (this->*s_onms_states[old_state].state)();
    m_state_timer++;
    if (old_state != m_move_dir)
        m_state_timer = 0;

    update_model_mtx();
    if (is_clsn_in_range(0, 0) != 0)
        sync_collider_to_model();

    if (m_roll_done == 1) {
        if (m_angle.x != 0 || m_angle.y != 0 || m_angle.z != 0) {
            m_base_mtx = m_model.mat4x3;
            m_angle.x = 0;
            m_angle.y = 0;
            m_angle.z = 0;
        }
    }

    md_cc_ac_pos_c.clear();
    FxVec3 offset;
    offset.x = 0;
    offset.y = -FX32_CONST(250);
    offset.z = 0;
    md_cc_ac_pos_c.set_pos_relative_to_actor(offset);
    md_cc_ac_pos_c.refresh_frame();
    return 1;
}

int daOnms_c::init_resources()
{
    void* f;
    FxVec3 scaled_pos;

    f = dExtSimpleModel_c::load_file(g_onimasu_model_file);
    m_model.set_file((BMDFile*)f, 1, -1);

    m_with_mesh_clsn.init(this, FX32_CONST(250), 0, 0, 0);
    m_with_mesh_clsn.set_lim_mov_flag();

    m_move_kind = create_param & ONMS_MOVE_KIND_PARAM_MASK;
    if (m_move_kind != MOVE_ALONG_PATH) {
        m_move_seq = s_move_sequences[m_move_kind];
        m_move_seq_index = 0;
        m_move_dir = *m_move_seq;
    } else {
        m_path_ptr.from_id((create_param >> 8) & ONMS_PARAM_PATH_ID_MASK);
        m_path_node_count = m_path_ptr.count_points();
        m_path_node_index = 0;
        m_path_ptr.get_node(m_path_node, m_path_node_index);
        next_path_node();
    }

    m_pos.y += FX32_CONST(250);
    m_rest_pos.x = m_pos.x;
    m_rest_pos.y = m_pos.y;
    m_rest_pos.z = m_pos.z;
    vec3_asr(&scaled_pos, ActorPos(this), ONMS_POS_SHIFT);

    matrix4_x3_from_translation(&g_scratch_mtx, scaled_pos.x, scaled_pos.y, scaled_pos.z);
    m_model.mat4x3 = g_scratch_mtx;
    m_base_mtx = m_model.mat4x3;

    sync_collider_to_model();

    f = dBgW_Kc::load_file(g_onimasu_collision_file);
    m_mesh_collider.set_file(
            (KCLFile*)f, m_clsn_mat, FX32_CONST(1.0), m_angle.y, *(CLPSBlock*)(&s_onimasu_clps_block)
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);

    m_orient_bits = ((m_angle.x >> 0xe) & ONMS_ORIENT_X_MASK);
    m_orient_bits |= (m_angle.y >> 0xc) & ONMS_ORIENT_Y_MASK;
    m_orient_bits |= (m_angle.z >> 0xa) & ONMS_ORIENT_Z_MASK;

    {
        FxVec3 offset;
        offset.x = 0;
        offset.y = -FX32_CONST(250);
        offset.z = 0;
        md_cc_ac_pos_c.init(
                this, offset, FX32_CONST(200), FX32_CONST(400), DCC_CHAR_MOVEMENT, ONMS_VULN_FLAGS
        );
    }

    m_player_actor = 0;
    return 1;
}

daOnms_c* da_onms_c_class_init()
{
    return new daOnms_c();
}

ModelFileRef g_onimasu_model_file(ASSET_ONIMASU_BMD);
CollisionFileRef g_onimasu_collision_file(ASSET_ONIMASU_KCL);
DaOnmsCStateEntry s_onms_states[9] = {
    &daOnms_c::state_land,       &daOnms_c::state_sit_still,
    &daOnms_c::state_roll_pos_z, &daOnms_c::state_roll_neg_z,
    &daOnms_c::state_roll_neg_x, &daOnms_c::state_roll_pos_x,
    &daOnms_c::state_knocked,    reinterpret_cast<da_onms_c_state>(&daOnms_c::state_bounce),
    &daOnms_c::state_sink,
};
