#include "engine/collision/surface_params.h"
#include "game/actors/enemy/mad_piano.h"
#include "game/actors/enemy/mad_piano_resources.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define PIANO_DIST_NONE 0x7fffffff

#define PIANO_HURT_DAMAGE 3

#define PIANO_NUM_CYLINDER_CLSN 2

#define PIANO_INIT_STATE_ATTACK_ATTACK_TIMER_FRAMES 30

#define PIANO_CLSN_SCALE 0x199

#define PIANO_SHADOW_ALPHA 15
#define PIANO_CLSN_REACH FX32_CONST(36)
#define PIANO_TURN_STEP 0x200

#define ACTOR_PLAYER 191

extern ModelFileRef s_piano_model_file;
extern CollisionFileRef s_piano_collision_file;
extern AnimationFileRef s_piano_attack_animation_file;
CLPSBlock s_piano_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY },
};

daPiano_c* da_piano_c_class_init()
{
    return new daPiano_c();
}

int daPiano_c::init_resources()
{
    int i;
    dCcAcPos_c* cylinder;
    void* f;

    f = dExtSimpleModel_c::load_file(s_piano_model_file);
    m_anm_model.set_file((BMDFile*)f, 1, -1);
    m_shadow_model1.init_cuboid();
    m_shadow_model2.init_cuboid();
    m_shadow_model3.init_cylinder();
    f = dExtFrameCtrl_c::load_file(s_piano_attack_animation_file);
    m_anm_model.set_anim((BCAFile*)f, ANIM_LOOP, FX32_ONE, 0);
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_with_mesh_clsn.init(this, FX32_CONST(345), FX32_CONST(345), 0, 0);
    for (i = 0, cylinder = m_cylinder_clsn; i < PIANO_NUM_CYLINDER_CLSN; i++) {
        cylinder->init(this, m_pos, FX32_CONST(155), FX32_CONST(250), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
        cylinder++;
    }
    f = dBgW_Kc::load_file(s_piano_collision_file);
    m_mesh_collider.set_file((KCLFile*)f, m_clsn_mat, PIANO_CLSN_SCALE, m_angle.y, s_piano_clps_block);
    update_model_matrix();
    update_clsn_matrix();
    update_shadows();
    return 1;
}

int daPiano_c::behavior()
{
    call_state_behavior();
    update_pos(0);
    if (vec3_horz_dist(&m_home_pos, &m_pos) > FX32_CONST(384)) {
        m_pos.x = m_prev_pos.x;
        m_pos.y = m_prev_pos.y;
        m_pos.z = m_prev_pos.z;
    }
    if (m_pos.y <= m_min_pos_y)
        m_pos.y = m_min_pos_y;
    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
    m_with_mesh_clsn.set_radius(FX32_CONST(345));
    m_with_mesh_clsn.set_height(FX32_CONST(345));
    if (closest_player()->m_is_vanish != 0) {
        if (m_mesh_collider.is_enabled())
            m_mesh_collider.disable();
    } else {
        is_clsn_in_range(FX32_CONST(500), 0);
    }
    update_model_matrix();
    update_clsn_matrix();
    update_shadows();
    return 1;
}

int daPiano_c::render()
{
    m_anm_model.render(0);
    return 1;
}

int daPiano_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    s_piano_model_file.release();
    s_piano_attack_animation_file.release();
    s_piano_collision_file.release();
    return 1;
}

typedef void (daPiano_c::*piano_pmf)();
struct PianoStateEntry {
    piano_pmf pmf[2];
};
extern PianoStateEntry s_piano_states[2];

enum PianoState {
    STATE_SEARCH = 0,
    kStateAttack = 1
};

void daPiano_c::call_state_behavior()
{
    int cur = m_state_idx;
    (this->*s_piano_states[cur].pmf[1])();
}

void daPiano_c::set_state(int state)
{
    m_state_idx = state;
    int cur = m_state_idx;
    (this->*s_piano_states[cur].pmf[0])();
}

int daPiano_c::is_target_moving(dActor_c* cand)
{
    if (cand->m_speed.y > FX32_CONST(20) || cand->m_horz_speed > FX32_CONST(20))
        return 1;
    return 0;
}

void daPiano_c::init_state_search()
{
    this->m_horz_speed = 0;
}

void daPiano_c::state_search()
{
    extern unsigned char g_num_players;
    extern daPly_c* g_players[];

    FxVec3 tip;
    FxVec3 v;
    int best_dist;
    int i;
    daPly_c* cand;
    int dist;
    int j;

    best_dist = PIANO_DIST_NONE;
    for (i = 0; i < g_num_players; i++) {
        cand = g_players[i];
        if (cand == 0)
            continue;
        vec3_sub(&v, &this->m_pos, &cand->m_pos);
        dist = VEC_Mag(&v);
        if (is_target_moving(cand) != 0 && dist < FX32_CONST(500) && dist < best_dist) {
            this->m_target = cand;
            set_state(kStateAttack);
            return;
        }
    }

    tip = this->m_pos;
    tip.x += FX_MUL(FX_SinIdx((u16)this->m_angle.y >> 4), PIANO_CLSN_REACH);
    tip.z += FX_MUL(FX_CosIdx((u16)this->m_angle.y >> 4), PIANO_CLSN_REACH);

    this->m_cylinder_clsn[0].pos = this->m_pos;
    this->m_cylinder_clsn[1].pos = tip;

    for (j = 0; j < PIANO_NUM_CYLINDER_CLSN; j++) {
        this->m_cylinder_clsn[j].radius = FX32_CONST(155);
        this->m_cylinder_clsn[j].clear();
    }
}

void daPiano_c::init_state_attack()
{
    this->m_anm_model.speed = FX32_ONE;
    this->m_attack_timer = PIANO_INIT_STATE_ATTACK_ATTACK_TIMER_FRAMES;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

void daPiano_c::state_attack()
{
    daPly_c* victim;
    int i;
    FxVec3 tip;
    FxVec3 hurt_pos;
    FxVec3 diff;
    int dist;
    dActor_c* target;
    int k;

    if (dec_if_above0_byte(&this->m_attack_timer) != 0)
        return;

    this->m_horz_speed = FX32_CONST(5);
    victim = 0;
    for (i = 0; i < PIANO_NUM_CYLINDER_CLSN; i++) {
        int id = this->m_cylinder_clsn[i].other_owner;
        if (id != 0) {
            victim = static_cast<daPly_c*>(dActor_c::find_with_id(id));
            if (victim != 0) {
                if (is_player_actor(victim)) {
                    hurt_pos = this->m_pos;
                    victim->hurt(hurt_pos, PIANO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                }
            }
        }
        if (victim != 0)
            break;
    }

    if ((u16)(this->m_anm_model.curr_frame >> 12) == 0)
        play_bank3_sound_at(NCS_SE_SCT_PIA_ATTACK, &this->m_cam_space_pos);

    target = this->m_target;
    if (target != 0) {
        vec3_sub(&diff, &this->m_pos, &target->m_pos);
        dist = VEC_Mag(&diff);
        approach_linear(
                this->m_prev_angle.y, vec3_horz_angle(&this->m_pos, &this->m_target->m_pos), PIANO_TURN_STEP
        );
        this->m_angle.y = this->m_prev_angle.y;
        if (dist > FX32_CONST(939)) {
            if ((u16)(this->m_anm_model.curr_frame >> 12) == 0) {
                set_state(STATE_SEARCH);
                return;
            }
        }
    } else {
        if ((u16)(this->m_anm_model.curr_frame >> 12) == 0) {
            set_state(STATE_SEARCH);
            return;
        }
    }

    this->m_anm_model.advance();

    tip = this->m_pos;
    tip.x += FX_MUL(FX_SinIdx((u16)this->m_angle.y >> 4), PIANO_CLSN_REACH);
    tip.z += FX_MUL(FX_CosIdx((u16)this->m_angle.y >> 4), PIANO_CLSN_REACH);

    this->m_cylinder_clsn[0].pos = this->m_pos;
    this->m_cylinder_clsn[1].pos = tip;

    for (k = 0; k < PIANO_NUM_CYLINDER_CLSN; k++) {
        this->m_cylinder_clsn[k].radius = FX32_CONST(155);
        this->m_cylinder_clsn[k].clear();
        if (this->closest_player()->m_is_vanish == 0)
            this->m_cylinder_clsn[k].refresh_frame();
    }
}

void daPiano_c::update_model_matrix()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = m_pos.y >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
}

void daPiano_c::update_clsn_matrix()
{
    m_clsn_mat = m_anm_model.mat4x3;
    m_clsn_mat.t.x = m_pos.x;
    m_clsn_mat.t.y = m_pos.y;
    m_clsn_mat.t.z = m_pos.z;
    m_mesh_collider.transform(m_clsn_mat, m_angle.y);
}

void daPiano_c::update_shadows()
{
    FxVec3 in, out;

    in.x = FX32_CONST(64);
    in.y = 0;
    out.x = 0;
    out.y = 0;
    out.z = 0;
    in.z = -FX32_CONST(16);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    MTX_MultVec43(&in, &g_scratch_mtx, &out);
    VEC_Add(&out, &m_pos, &out);
    matrix4_x3_from_rotation_y(&m_shadow_mats[2], m_angle.y);
    m_shadow_mats[2].t.x = out.x >> 3;
    m_shadow_mats[2].t.y = m_pos.y >> 3;
    m_shadow_mats[2].t.z = out.z >> 3;

    out.x = 0;
    out.y = 0;
    out.z = 0;
    in.y = 0;
    in.z = 0;
    in.x = -FX32_CONST(96);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    MTX_MultVec43(&in, &g_scratch_mtx, &out);
    VEC_Add(&out, &m_pos, &out);
    matrix4_x3_from_rotation_y(&m_shadow_mats[0], m_angle.y);
    m_shadow_mats[0].t.x = out.x >> 3;
    m_shadow_mats[0].t.y = m_pos.y >> 3;
    m_shadow_mats[0].t.z = out.z >> 3;

    out.x = 0;
    out.y = 0;
    out.z = 0;
    in.x = 0;
    in.y = 0;
    in.z = -FX32_CONST(16);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    MTX_MultVec43(&in, &g_scratch_mtx, &out);
    VEC_Add(&out, &m_pos, &out);
    matrix4_x3_from_rotation_y(&m_shadow_mats[1], m_angle.y);
    m_shadow_mats[1].t.x = out.x >> 3;
    m_shadow_mats[1].t.y = m_pos.y >> 3;
    m_shadow_mats[1].t.z = out.z >> 3;

    drop_shadow_rad_height(
            m_shadow_model3, m_shadow_mats[2], FX32_CONST(240), FX32_CONST(80), PIANO_SHADOW_ALPHA
    );
    drop_shadow_scale_xyz(
            m_shadow_model1,
            m_shadow_mats[0],
            FX32_CONST(160),
            FX32_CONST(80),
            FX32_CONST(272),
            PIANO_SHADOW_ALPHA
    );
    drop_shadow_scale_xyz(
            m_shadow_model2,
            m_shadow_mats[1],
            FX32_CONST(128),
            FX32_CONST(80),
            FX32_CONST(240),
            PIANO_SHADOW_ALPHA
    );
}

ModelFileRef s_piano_model_file(MAD_PIANO_MODEL_ASSET);
CollisionFileRef s_piano_collision_file(MAD_PIANO_COLLISION_ASSET);
AnimationFileRef s_piano_attack_animation_file(MAD_PIANO_ATTACK_ANIMATION_ASSET);

PianoStateEntry s_piano_states[2] = {
    { &daPiano_c::init_state_search, &daPiano_c::state_search },
    { &daPiano_c::init_state_attack, &daPiano_c::state_attack },
};

u32 s_piano_bss_tail[1];
