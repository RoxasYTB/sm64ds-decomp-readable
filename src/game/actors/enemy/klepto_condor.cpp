enum DaJangoCAssetId {
    ASSET_JANGO_BMD = 0x0348,
    ASSET_JANGO_ATTACK_BCA = 0x0349,
    ASSET_JANGO_DAMAGE_BCA = 0x034a,
    ASSET_JANGO_FLY_BCA = 0x034b
};

#include "game/actors/enemy/klepto_condor.h"
#include "base_types.h"
#include "game/game_common.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/approach.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"

#define JANGO_NO_ITEM 0xff
#define JANGO_STAR_PARAM_INIT 0x50
#define JANGO_STAR_PARAM_DROP 0x40
#define JANGO_SILVER_STAR_PARAM_DROP 0x10
#define JANGO_HELD_ITEM_JOINT 6
#define JANGO_PATH_TURN_DIV 10
#define JANGO_CIRCLE_RAND_MASK 3
#define JANGO_CIRCLE_STEP_FRAMES 100
#define JANGO_CIRCLE_MIN_FRAMES 300
#define JANGO_BANK_DIV 3
#define JANGO_ATTACK_ANIM_RUNNING 2
#define JANGO_ATTACK_ANIM_END 0x18
#define JANGO_SWOOP_RAND_MASK 0xf
#define JANGO_SWOOP_MIN_FRAMES 20
#define JANGO_SWOOP_TURN_BASE 0x300
#define JANGO_SWOOP_TURN_RAND_MASK 3
#define JANGO_HIT_FLAGS_FROM_PLAYER (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG)
#define JANGO_BEHAVIOR_TIMER_FRAMES 30
#define JANGO_ENTER_FLY_PATH_STATE_TIMER_FRAMES 60
#define JANGO_ENTER_CIRCLE_STATE_LEAVE_DELAY_FRAMES 2
#define JANGO_UPDATE_CIRCLE_STATE_TIMER_FRAMES 30
#define JANGO_ENTER_SWOOP_STATE_TIMER_FRAMES 50
#define JANGO_UPDATE_SWOOP_STATE_TIMER_FRAMES 30
#define JANGO_ENTER_HURT_STATE_TIMER_FRAMES 30
#define JANGO_UPDATE_HURT_STATE_TIMER_FRAMES 30
#define JANGO_HANDLE_CYLINDER_HIT_TIMER_FRAMES 30

#define JANGO_PATH_ID_PARAM_MASK 0xff
#define JANGO_CARRIED_ITEM_PARAM_SHIFT 8
#define JANGO_CARRIED_ITEM_PARAM_MASK 0xf
#define JANGO_HELD_ITEM_PARAM_SHIFT 0xc
#define JANGO_HELD_ITEM_PARAM_MASK 0xf

#define JANGO_BLEND_FRAMES 4

#define JANGO_POS_SHIFT 3
extern "C" int angle_delta(int a, int b);
#include "engine/path/path_cursor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_file_decls.h"
#include "engine/save/save_file.h"
#include "game/player/player_actor.h"
#include "engine/model/model_blended.h"
#include "engine/animation/frame_control.h"
#include "game/actors/item/cap.h"
#include "audio/sound_player.h"
#include "game/stage/area_ids.h"

#define JANGO_SILVER_STAR_MODE 2
#define JANGO_NUM_PATH_NODES 4
#define JANGO_PATH_PICK_PERIOD 8

#define JANGO_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | 0x30800)

#define JANGO_SHADOW_ALPHA 15

#define MFLAG_OFF_SCREEN 0x8

typedef int (daJango_c::*jango_pmf)();

struct JangoSwoopRec {
    jango_pmf enter;
    jango_pmf update;
    u8 tail_fill[4];

    JangoSwoopRec()
    {
        enter = &daJango_c::enter_swoop_state;
        update = &daJango_c::update_swoop_state;
    }
};

extern ModelFileRef g_jango_model_file;
extern AnimationFileRef g_jango_attack_animation_file;
extern AnimationFileRef g_jango_damage_animation_file;
extern AnimationFileRef g_jango_fly_animation_file;
extern jango_pmf s_fly_path_state[2];
extern jango_pmf s_circle_state[2];
extern jango_pmf s_hurt_state[2];
extern jango_pmf s_rise_state[2];
extern JangoSwoopRec s_swoop_state;

enum Bool {
    FALSE,
    TRUE
};

struct BCAFile;

extern signed char g_current_sublevel;
void play_bank3_sound_at_position(unsigned int, const FxVec3*);
extern ModelFileRef g_mario_cap_model_file;
extern ModelFileRef g_luigi_cap_model_file;
extern ModelFileRef g_wario_cap_model_file;
extern daPly_c* g_players[];

enum {
    ACTOR_STAR = 178,
    ACTOR_SILVER_STAR = 179,
    ACTOR_PLAYER = 191,
    ACTOR_OBJ_MARIO_CAP = 269
};

enum {
    SPAWN_ITEM_SILVER_STAR = 2
};
enum {
    CARRIES_NO_STAR = 0,
    CARRIES_STAR = 1
};

enum {
    SND_HELD_RELEASED = 0xa,
    SND_AT_SWOOP_ENTER = 0xee,
    SND_AT_HURT_ENTER = 0xef
};
enum {
    PARTICLE_AT_HURT_ENTER = 0x7e
};

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

static inline int is_no_control(daPly_c* player)
{
    return player->m_is_no_control != 0;
}

daJango_c* da_jango_c_class_init()
{
    return new daJango_c();
}

s32 daJango_c::on_aimed_at_with_egg()
{
    return FX32_CONST(112);
}

int daJango_c::init_resources()
{
    void* bmd;
    dActor_c* spawned;
    daPly_c* pl;

    bmd = dExtSimpleModel_c::load_file(g_jango_model_file);
    m_blend_anm_model.set_file((BMDFile*)bmd, 1, -1);
    m_shadow_model.init_cylinder();
    dExtFrameCtrl_c::load_file(g_jango_attack_animation_file);
    dExtFrameCtrl_c::load_file(g_jango_damage_animation_file);
    dExtFrameCtrl_c::load_file(g_jango_fly_animation_file);
    dExtSimpleModel_c::load_file(g_mario_cap_model_file);
    dExtSimpleModel_c::load_file(g_luigi_cap_model_file);
    dExtSimpleModel_c::load_file(g_wario_cap_model_file);

    mPathId = create_param & JANGO_PATH_ID_PARAM_MASK;
    m_carried_item = (create_param >> JANGO_CARRIED_ITEM_PARAM_SHIFT) & JANGO_CARRIED_ITEM_PARAM_MASK;
    m_held_item_param = (create_param >> JANGO_HELD_ITEM_PARAM_SHIFT) & JANGO_HELD_ITEM_PARAM_MASK;
    if (mPathId < 0)
        mPathId = 0;
    if (m_carried_item == JANGO_NO_ITEM)
        m_carried_item = 0;
    if (m_carried_item == SPAWN_ITEM_SILVER_STAR) {
        m_silver_star_flag = JANGO_SILVER_STAR_MODE;
        m_carried_item = CARRIES_STAR;
    }

    PathRef path1;
    path1.from_id(mPathId);
    m_path_node_count = JANGO_NUM_PATH_NODES;
    m_terminal_velocity = -FX32_CONST(30);
    m_spawn_pos.x = m_pos.x;
    m_spawn_pos.y = m_pos.y;
    m_spawn_pos.z = m_pos.z;
    md_cc_ac_c1.init(this, FX32_CONST(100), FX32_CONST(160), DCC_CHAR_MOVEMENT | DCC_ENEMY, JANGO_VULN_FLAGS);
    md_cc_ac_c2.init(this, FX32_CONST(60), FX32_CONST(160), DCC_ENEMY, 0);
    m_with_mesh_clsn.init(this, FX32_CONST(30), FX32_CONST(30), 0, 0);

    PathRef path2;
    path2.from_id(mPathId);
    path2.get_node(m_path_node_pos, m_path_node_index);
    m_blend_anm_model.speed = FX32_ONE;
    m_held_actor_id = 0;

    if (m_carried_item == CARRIES_STAR) {
        if (m_silver_star_flag != JANGO_SILVER_STAR_MODE) {
            spawned = dActor_c::spawn(
                    ACTOR_STAR, m_held_item_param | JANGO_STAR_PARAM_INIT, m_pos, 0, m_area_id, -1
            );
        } else {
            spawned = dActor_c::spawn(ACTOR_SILVER_STAR, JANGO_STAR_PARAM_INIT, m_pos, 0, m_area_id, -1);
        }
        if (spawned != 0) {
            m_held_actor_id = spawned->unique_id;

            spawned->set_ranges(FX32_CONST(100), FX32_CONST(600), FX32_CONST(8000), FX32_CONST(8000));
        }
        m_pos.x = m_path_node_pos.x;
        m_pos.y = m_path_node_pos.y;
        m_pos.z = m_path_node_pos.z;
        change_state(&s_fly_path_state);
    } else {
        pl = g_players[0];

        if (pl != 0 && pl->create_param != PLAYER_CHAR_YOSHI && SaveImage::has_player_lost_cap() != 0) {
            {
                unsigned int hat = pl->m_character;
                int area = m_area_id;
                unsigned int param = 0;
                param = param | (hat << 8);
                spawned = dActor_c::spawn(ACTOR_OBJ_MARIO_CAP, param, m_pos, 0, area, -1);
            }
            if (spawned != 0) {
                spawned->set_ranges(FX32_CONST(100), FX32_CONST(600), FX32_CONST(8000), FX32_CONST(8000));
                m_held_actor_id = spawned->unique_id;
            }
        }
        m_target_angle_y = vec3_horz_angle(&m_pos, &m_spawn_pos);
        change_state(s_circle_state);
    }
    return 1;
}

typedef int (daJango_c::*PMF)();
struct StateRecord {
    PMF enter;
    PMF update;
};
struct dCc_c;
struct dBgCh_Actr;

int daJango_c::behavior()
{
    StateRecord* m;

    dec_if_above0_short(&m_state_timer);
    dec_if_above0_short(&m_timer);

    m = (StateRecord*)m_state;
    if (m->update != 0)
        (this->*(m->update))();

    {
        int accum = m_speed.y;
        int a0 = m_vert_accel;
        int lim = m_terminal_velocity;
        int sum = accum + a0;
        if (sum >= lim)
            lim = sum;
        int t = m_speed.z;
        m_speed.y = lim;
        m_speed.z = t;
    }
    update_pos_with_only_speed(&md_cc_ac_c1);
    update_wm_clsn(m_with_mesh_clsn, 0);

    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    m_angle.z = m_prev_angle.z;
    update_model_and_shadow();

    unsigned int actorId = m_held_actor_id;
    if (actorId != 0) {
        dActor_c* p = dActor_c::find_with_id(actorId);
        if (p != 0) {
            if (m_carried_item == CARRIES_STAR) {
                p->m_pos.x = m_held_pos.x;
                p->m_pos.y = m_held_pos.y;
                p->m_pos.z = m_held_pos.z;
            } else if (static_cast<daObjMarioCap_c*>(p)->m_taken == 0) {
                p->m_pos.x = m_held_pos.x;
                p->m_pos.y = m_held_pos.y;
                p->m_pos.z = m_held_pos.z;
            } else {
                m_held_actor_id = 0;
                ((void (*)(int, int))sound_play_bank2_2_d)(SND_HELD_RELEASED, 0);
                m_timer = JANGO_BEHAVIOR_TIMER_FRAMES;
                change_state(s_circle_state);
            }
        } else {
            m_held_actor_id = 0;
            ((void (*)(int, int))sound_play_bank2_2_d)(SND_HELD_RELEASED, 0);
            m_timer = JANGO_BEHAVIOR_TIMER_FRAMES;
            change_state(s_circle_state);
        }
    } else if (m_carried_item == CARRIES_STAR && m_silver_star_flag != JANGO_SILVER_STAR_MODE) {
        if (is_off_screen(this))
            mark_for_destruction();
    }

    m_blend_anm_model.advance();
    if (m_state != (void*)s_hurt_state) {
        handle_cylinder_hit();
    }

    md_cc_ac_c1.clear();
    md_cc_ac_c1.refresh_frame();
    md_cc_ac_c2.clear();
    md_cc_ac_c2.refresh_frame();

    return 1;
}

int daJango_c::render()
{
    m_blend_anm_model.render(0);
    return 1;
}

void daJango_c::on_pending_destroy()
{ }

int daJango_c::cleanup_resources()
{
    g_mario_cap_model_file.release();
    g_luigi_cap_model_file.release();
    g_wario_cap_model_file.release();
    g_jango_model_file.release();
    g_jango_attack_animation_file.release();
    g_jango_damage_animation_file.release();
    g_jango_fly_animation_file.release();
    return 1;
}

void daJango_c::update_model_and_shadow()
{
    FxVec3 v;
    dActor_c* actor;

    vec3_asr(&v, &m_pos, JANGO_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_zxy_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_blend_anm_model.mat4x3 = g_scratch_mtx;

    if (m_held_actor_id != 0) {
        actor = dActor_c::find_with_id(m_held_actor_id);
        if (actor != 0) {
            m_held_pos.x = 0;
            m_held_pos.y = 0;
            m_held_pos.z = 0;
            MTX_Concat43(
                    &m_blend_anm_model.data.transforms[JANGO_HELD_ITEM_JOINT],
                    &m_blend_anm_model.mat4x3,
                    &m_held_mat
            );
            m_held_pos.x = g_scratch_mtx.t.x;
            m_held_pos.y = g_scratch_mtx.t.y;
            m_held_pos.z = g_scratch_mtx.t.z;
            m_held_pos.x <<= 3;
            m_held_pos.y <<= 3;
            m_held_pos.z <<= 3;
            if (m_carried_item == CARRIES_STAR) {
                matrix4_x3_from_translation(&g_scratch_mtx, -FX32_CONST(13), FX32_CONST(3), -FX32_CONST(4));
                matrix4_x3_apply_in_place_to_rotation_xyz_ext(
                        &g_scratch_mtx, 0, -DEG(180), -FX32_CONST(4.25)
                );
            } else {
                matrix4_x3_from_translation(&g_scratch_mtx, -FX32_CONST(7), FX32_CONST(1.5), 0);
                matrix4_x3_apply_in_place_to_rotation_xyz_ext(
                        &g_scratch_mtx, -DEG(67.5), -DEG(180), -FX32_CONST(4)
                );
            }
            MTX_Concat43(&g_scratch_mtx, &m_held_mat, &m_held_mat);
            actor->m_carry_matrix = &m_held_mat;
        }
    }

    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x >> 3, (m_pos.y - FX32_CONST(24)) >> 3, m_pos.z >> 3);
    m_shadow_mat = g_scratch_mtx;
    drop_shadow_rad_height(m_shadow_model, m_shadow_mat, FX32_CONST(64), FX32_CONST(600), JANGO_SHADOW_ALPHA);
}

int daJango_c::change_state(void* p)
{
    StateRecord* qq = (StateRecord*)p;
    m_state = qq;
    StateRecord* q = (StateRecord*)m_state;
    if (q->enter == 0)
        return 1;
    return (this->*q->enter)();
}

int daJango_c::enter_fly_path_state()
{
    FxVec3 input;
    FxVec3 output;

    m_speed.x = 0;
    m_speed.y = 0;
    m_speed.z = 0;

    if (m_rise_to_far_node == 1) {
        input.x = 0;
        input.y = 0;
        input.z = 0;
        output.x = 0;
        output.y = 0;
        output.z = 0;
        input.z = FX32_CONST(20);
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, -DEG(90));
        MTX_MultVec43(&input, &g_scratch_mtx, &output);
        m_speed.y = output.y;
        m_state_timer = JANGO_ENTER_FLY_PATH_STATE_TIMER_FRAMES;
    }

    m_blend_anm_model.set_anim(
            *(BCAFile*)g_jango_fly_animation_file.file_ptr, JANGO_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
    );
    return 1;
}

int daJango_c::update_fly_path_state()
{
    PathRef path;
    int zero[6];
    FxVec3 node;
    FxVec3 node2;
    FxVec3 diff;
    FxVec3 scaled;
    int len;
    s32 idx;

    path.from_id(mPathId);
    zero[0] = 0;
    zero[1] = 0;
    zero[2] = 0;
    zero[3] = 0;
    zero[4] = 0;
    zero[5] = 0;
    path.get_node(node, m_path_node_index);
    approach_angle(
            &m_prev_angle.y, vec3_horz_angle(&m_pos, &node), JANGO_PATH_TURN_DIV, DEG(2.8125), DEG(1.40625)
    );
    approach_angle(&m_prev_angle.z, 0, JANGO_PATH_TURN_DIV, DEG(1.40625), DEG(0.44));

    idx = m_path_node_index - 1;
    if (idx < 0)
        idx = m_path_node_count - 1;
    path.get_node(node2, idx);
    vec3_sub(&diff, &m_pos, &node);
    len = VEC_Mag(&diff);

    if (len == 0 || len <= FX32_CONST(20)) {
        m_path_pick_tick = JANGO_PATH_PICK_PERIOD - 1;
        if (m_silver_star_flag == JANGO_SILVER_STAR_MODE
            || (u8)(s8)(g_current_sublevel - SUBLEVEL_TIBI_DEKA_D) <= 1) {
            m_path_node_index++;
            if (m_path_node_index >= JANGO_NUM_PATH_NODES)
                m_path_node_index = 0;
        } else if (change_target() == 0) {
            u32 r = (u32)random_int_internal(&g_actor_rng.value) >> 8 & (JANGO_NUM_PATH_NODES - 1);
            if (m_path_node_index != r) {
                m_path_node_index = r;
            } else {
                m_path_node_index++;
                m_path_node_index &= JANGO_NUM_PATH_NODES - 1;
            }
        }
        m_pos.x = node.x;
        m_pos.y = node.y;
        m_pos.z = node.z;
        m_path_node_pos.x = m_pos.x;
        m_path_node_pos.y = m_pos.y;
        m_path_node_pos.z = m_pos.z;
        zero[2] = 0;
        zero[0] = 0;
        zero[1] = 0;
        zero[2] = FX32_CONST(20);
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
        MTX_MultVec43((FxVec3*)zero, &g_scratch_mtx, &m_speed);
        change_state(s_circle_state);
        return 1;
    }

    if (angle_delta(vec3_horz_angle(&m_pos, &node), m_angle.y) < DEG(45)) {
        int s;
        zero[1] = m_pos.y;
        s = FX_Div(FX32_CONST(20), len);
        vec3_mul_scalar(&scaled, &diff, s);
        VEC_Subtract(&m_pos, &scaled, &m_pos);
        if (m_rise_to_far_node == 1) {
            m_pos.y = zero[1];
            if (m_state_timer == 0) {
                m_speed.y = 0;
                m_rise_to_far_node = 0;
            }
        }
    }
    return 1;
}

int daJango_c::enter_circle_state()
{
    m_target_angle_y = m_angle.y;
    m_state_param = 0;
    m_state_timer = (((unsigned int)random_int_internal(&g_actor_rng.value) >> 8) & JANGO_CIRCLE_RAND_MASK)
                    * JANGO_CIRCLE_STEP_FRAMES
            + JANGO_CIRCLE_MIN_FRAMES;
    if (m_hit_player == 1) {
        m_state_timer = 0;
        m_hit_player = 0;
    }
    m_leave_delay = 0;
    m_blend_anm_model.set_anim(
            *(BCAFile*)g_jango_fly_animation_file.file_ptr, JANGO_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
    );
    if (m_silver_star_flag == JANGO_SILVER_STAR_MODE
        || (unsigned char)(signed char)(g_current_sublevel - SUBLEVEL_TIBI_DEKA_D) <= 1) {
        m_leave_delay = JANGO_ENTER_CIRCLE_STATE_LEAVE_DELAY_FRAMES;
        m_state_timer = 0;
    }
    return 1;
}

int daJango_c::update_circle_state()
{
    s16 ang_v;
    s16 ang_d;
    daPly_c* player;
    FxVec3 ppos;
    FxVec3 node;
    int thr;
    s8 stage;
    int* pp;
    int coord;

    if (m_timer != 0) {
        if (m_with_mesh_clsn.is_on_wall() != 0) {
            m_target_angle_y = (s16)(m_prev_angle.y + DEG(90));
        } else {
            m_target_angle_y = vec3_horz_angle(&m_pos, &m_spawn_pos);
        }
        approach_linear(m_prev_angle.y, m_target_angle_y, DEG(22.5));
        approach_linear(m_prev_angle.x, vec3_vert_angle(&m_pos, &m_spawn_pos), DEG(7.03125));
        approach_linear(m_prev_angle.z, 0, DEG(7.03125));
        if (vec3_dist(&m_pos, &m_spawn_pos) < FX32_CONST(500)) {
            m_timer = 0;
        } else {
            m_timer = JANGO_UPDATE_CIRCLE_STATE_TIMER_FRAMES;
        }
        update_circle_velocity();
        return 1;
    }

    if (m_carried_item == CARRIES_NO_STAR && m_held_actor_id == 0) {
        ang_v = vec3_vert_angle(&m_pos, &m_spawn_pos);
        ang_d = (s16)(angle_delta(m_target_angle_y, m_prev_angle.y) / JANGO_BANK_DIV);
    } else {
        ang_v = vec3_vert_angle(&m_pos, &m_path_node_pos);
        ang_d = (s16)(angle_delta(m_target_angle_y, m_prev_angle.y) / JANGO_BANK_DIV);
    }

    if (g_current_sublevel == SUBLEVEL_DESERT_LAND) {
        approach_angle(&m_prev_angle.x, ang_v, JANGO_PATH_TURN_DIV, DEG(5.625), DEG(2.8125));
    } else {
        approach_linear(m_prev_angle.x, ang_v, DEG(4.21875));
    }
    approach_angle(&m_prev_angle.z, ang_d, JANGO_PATH_TURN_DIV, DEG(2.8125), DEG(1.40625));

    if (g_current_sublevel == SUBLEVEL_DESERT_LAND || m_silver_star_flag == JANGO_SILVER_STAR_MODE) {
        m_prev_angle.y -= DEG(2.8125);
    } else {
        m_prev_angle.y -= DEG(5.625);
    }

    if (m_held_actor_id == 0 && m_carried_item == CARRIES_NO_STAR) {
        if (SaveImage::has_player_lost_cap() == 0) {
            player = closest_player();
            if (player != 0) {
                pp = &player->m_pos.x;
                coord = pp[0];
                ppos.x = coord;
                coord = pp[1];
                stage = g_current_sublevel;
                ppos.y = coord;
                coord = pp[2];
                ppos.z = coord;
                if (stage != SUBLEVEL_DESERT_LAND
                    && (m_pos.y + FX32_CONST(40) < ppos.y || player->m_is_underwater != 0)) {
                    update_circle_velocity();
                    return 1;
                }
                thr = FX32_CONST(1000);
                ppos.y = m_pos.y;
                if (stage != SUBLEVEL_DESERT_LAND) {
                    thr = FX32_CONST(700);
                }
                if (vec3_dist(&m_pos, &ppos) < thr) {
                    if (!is_no_control(player) && player->m_is_vanish == 0)
                        change_state(&s_swoop_state);
                }
            }
        }
        update_circle_velocity();
        return 1;
    }

    if (ang_d < DEG(4.21875)) {
        if (m_state_param == 1) {
            m_blend_anm_model.set_anim(
                    *(BCAFile*)g_jango_fly_animation_file.file_ptr, JANGO_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
            );
            if (m_silver_star_flag == JANGO_SILVER_STAR_MODE
                || (unsigned)(u8)(s8)(g_current_sublevel - SUBLEVEL_TIBI_DEKA_D) <= 1u) {
                m_leave_delay--;
                if (m_leave_delay <= 0) {
                    m_leave_delay = 0;
                }
            }
            m_state_param = JANGO_ATTACK_ANIM_RUNNING;
        }
    } else if (m_state_param == 0) {
        m_blend_anm_model.set_anim(
                *(BCAFile*)g_jango_attack_animation_file.file_ptr, JANGO_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
        );
        m_state_param++;
    }

    if (m_state_param >= JANGO_ATTACK_ANIM_RUNNING) {
        m_state_param++;
        if (m_state_param > JANGO_ATTACK_ANIM_END) {
            m_state_param = 0;
        }
    }

    if (m_silver_star_flag != JANGO_SILVER_STAR_MODE && g_current_sublevel != SUBLEVEL_TIBI_DEKA_D
        && g_current_sublevel != SUBLEVEL_TIBI_DEKA_T
        && (m_carried_item != CARRIES_NO_STAR || m_held_actor_id != 0) && change_target() != 0
        && m_state_timer != 0) {
        m_state_timer = 0;
    }

    update_circle_velocity();

    if (m_state_timer == 0 && m_leave_delay == 0) {
        PathRef path;
        path.from_id(mPathId);
        path.get_node(node, m_path_node_index);
        if (angle_delta(vec3_horz_angle(&m_pos, &node), m_angle.y) < DEG(45)) {
            change_state(&s_fly_path_state);
        }
    }

    return 1;
}

int daJango_c::enter_swoop_state()
{
    if (g_current_sublevel == SUBLEVEL_DESERT_LAND) {
        m_state_timer = JANGO_ENTER_SWOOP_STATE_TIMER_FRAMES;
    } else {
        m_state_timer = (((unsigned)random_int_internal(&g_actor_rng.value) >> 8) & JANGO_SWOOP_RAND_MASK)
                + JANGO_SWOOP_MIN_FRAMES;
    }
    m_speed.x = 0;
    m_speed.y = 0;
    m_speed.z = 0;
    play_bank3_sound_at_position(SND_AT_SWOOP_ENTER, &m_cam_space_pos);
    m_state_param
            = ((((unsigned)random_int_internal(&g_actor_rng.value) >> 8) & JANGO_SWOOP_TURN_RAND_MASK) << 8)
            + JANGO_SWOOP_TURN_BASE;
    m_blend_anm_model.set_anim(
            *(BCAFile*)g_jango_attack_animation_file.file_ptr, JANGO_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
    );
    return 1;
}

int daJango_c::update_swoop_state()
{
    FxVec3 v;
    s16 pitch;
    daPly_c* player;
    int tx, ty, tz;

    pitch = 0;
    v.x = 0;
    v.y = 0;
    v.z = 0;
    player = closest_player();
    if (player != 0) {
        if (player->m_is_vanish == 1) {
            m_timer = JANGO_UPDATE_SWOOP_STATE_TIMER_FRAMES;
            change_state(s_circle_state);
            return 1;
        }

        VecFx32 t = *(VecFx32*)&player->m_pos;
        tx = t.x;
        {
            int y = player->m_ground_y;
            t.y = y;
            t.y = y + FX32_CONST(40);
        }
        tz = t.z;
        ty = t.y;
        FxVec3 hv;
        hv.x = tx;
        hv.y = ty;
        hv.z = tz;
        m_target_angle_y = vec3_horz_angle(&m_pos, &hv);
        FxVec3 vv;
        vv.x = tx;
        vv.y = ty;
        vv.z = tz;
        pitch = vec3_vert_angle(&m_pos, &vv);
    }
    if (g_current_sublevel == SUBLEVEL_DESERT_LAND) {
        approach_linear(m_prev_angle.y, m_target_angle_y, (s16)m_state_param);
        approach_linear(m_prev_angle.x, pitch, (s16)m_state_param);
    } else {
        approach_linear(m_prev_angle.y, m_target_angle_y, (s16)(m_state_param + DEG(7.03125)));
        approach_linear(m_prev_angle.x, pitch, (s16)(m_state_param + DEG(7.03125)));
    }
    v.z = FX32_CONST(30);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
    MTX_MultVec43(&v, &g_scratch_mtx, &m_speed);
    handle_cylinder_hit();
    if (m_state_timer == 0 || m_with_mesh_clsn.is_on_wall() != 0) {
        m_timer = JANGO_UPDATE_SWOOP_STATE_TIMER_FRAMES;
        change_state(s_circle_state);
    }
    return 1;
}

int daJango_c::enter_hurt_state()
{
    dActor_c* found;
    m_blend_anm_model.set_anim(
            *(BCAFile*)g_jango_damage_animation_file.file_ptr, JANGO_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    m_state_param = 1;
    if (m_held_actor_id != 0 && (found = dActor_c::find_with_id(m_held_actor_id)) != 0) {
        found->m_vert_accel = -FX32_CONST(2);
        found->m_terminal_velocity = -FX32_CONST(50);
        found->m_carry_matrix = 0;
        if (m_carried_item == CARRIES_STAR) {
            ((fBase_c*)found)->mark_for_destruction();
            if (m_silver_star_flag != JANGO_SILVER_STAR_MODE) {
                dActor_c::spawn(
                        ACTOR_STAR, m_held_item_param | JANGO_STAR_PARAM_DROP, m_pos, &m_angle, m_area_id, -1
                );
            } else {
                dActor_c::spawn(
                        ACTOR_SILVER_STAR, JANGO_SILVER_STAR_PARAM_DROP, m_pos, &m_angle, m_area_id, -1
                );
                m_carried_item = CARRIES_NO_STAR;
            }
        } else {
            sound_play_bank2_2_d(SND_HELD_RELEASED);
        }
        m_state_param = 0;
        m_held_actor_id = 0;
        m_timer = JANGO_ENTER_HURT_STATE_TIMER_FRAMES;
    }
    play_bank3_sound_at_position(SND_AT_HURT_ENTER, &m_cam_space_pos);
    ParticleFx::EffectSystem::new_simple(PARTICLE_AT_HURT_ENTER, m_pos.x, m_pos.y, m_pos.z);
    m_speed.x = 0;
    m_speed.y = 0;
    m_speed.z = 0;
    m_vert_accel = 0;
    return 1;
}

int daJango_c::update_hurt_state()
{
    int f = m_blend_anm_model.curr_frame;
    int fc = m_blend_anm_model.get_frame_count();
    if ((int)((unsigned int)(f << 4) >> 16) >= fc - 1) {
        m_timer = JANGO_UPDATE_HURT_STATE_TIMER_FRAMES;
        change_state(s_circle_state);
    }
    return 1;
}

int daJango_c::enter_rise_state()
{
    m_blend_anm_model.speed = FX32_CONST(2);
    m_speed.x = 0;
    m_speed.y = 0;
    m_speed.z = 0;
    m_vert_accel = 0;
    m_blend_anm_model.set_anim(
            *(BCAFile*)g_jango_fly_animation_file.file_ptr, JANGO_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
    );
    return 1;
}

int daJango_c::update_rise_state()
{
    m_speed.y = FX32_CONST(20);
    approach_linear(m_prev_angle.x, 0, DEG(4.21875));
    approach_linear(m_prev_angle.z, 0, DEG(4.21875));
    if (m_pos.y >= m_path_node_pos.y - FX32_CONST(2)) {
        m_speed.x = 0;
        m_speed.y = 0;
        m_speed.z = 0;
        m_pos.y = m_path_node_pos.y;
        m_blend_anm_model.speed = FX32_ONE;
        change_state(s_circle_state);
    }
    return 1;
}

int daJango_c::handle_cylinder_hit()
{
    daPly_c* pl;
    dActor_c* sp;
    FxVec3 pos;
    unsigned int flag;
    int fl;
    int id;
    enum Bool isPlayer;
    void* state;
    int r;
    u8 hc;
    u8 st;
    int newchar;

    id = md_cc_ac_c1.other_owner;
    if (id != 0) {
        pl = (daPly_c*)dActor_c::find_with_id(id);
        if (pl == 0)
            return (int)pl;
        fl = md_cc_ac_c1.hit_flags;
        if ((fl & DCC_EXPLOSION) != 0)
            return change_state(s_hurt_state);
        if ((fl & JANGO_HIT_FLAGS_FROM_PLAYER) != 0)
            return change_state(s_hurt_state);
        isPlayer = (enum Bool)(pl->actor_id_value == ACTOR_PLAYER);
        if (isPlayer) {
            if (bumped_underneath_by_player(*pl) == 1 || pl->m_is_metal == 1 || pl->is_on_shell() == 1)
                return change_state(s_hurt_state);
        }
    }

    id = md_cc_ac_c2.other_owner;
    if (id == 0)
        return id;
    pl = (daPly_c*)dActor_c::find_with_id(id);
    if (pl == 0)
        return (int)pl;
    isPlayer = (enum Bool)(pl->actor_id_value == ACTOR_PLAYER);
    if (!isPlayer)
        return (int)isPlayer;
    state = &s_swoop_state;
    if (m_state != state)
        return (int)state;
    r = pl->is_collecting_cap();
    if (r != 0)
        return r;
    r = m_held_actor_id;
    if (r != 0)
        return r;

    st = m_silver_star_flag;
    hc = pl->m_character;
    if (st != JANGO_SILVER_STAR_MODE && pl->m_has_wings == 0 && pl->m_is_balloon == 0 && pl->m_is_vanish == 0
        && pl->m_is_metal == 0 && pl->create_param != PLAYER_CHAR_YOSHI) {
        newchar = pl->create_param;
        if (hc != newchar) {
            pl->set_new_hat_character(hc, 0, 0);
        } else {
            r = SaveImage::has_player_lost_cap();
            if (r != 0)
                return r;
            SaveImage::player_lose_cap();
        }
        {
            int area = m_area_id;
            unsigned int ch = pl->create_param;
            unsigned int param = 0;
            param = param | (ch << 8);
            sp = dActor_c::spawn(ACTOR_OBJ_MARIO_CAP, param, m_pos, 0, area, -1);
        }
        if (sp != 0) {
            sp->set_ranges(FX32_CONST(100), FX32_CONST(600), FX32_CONST(8000), FX32_CONST(8000));
            m_held_actor_id = sp->unique_id;
            change_state(s_circle_state);
        }
    }

    m_hit_player = 1;
    flag = 0;
    if (m_silver_star_flag == JANGO_SILVER_STAR_MODE || pl->create_param == PLAYER_CHAR_YOSHI)
        flag = 1;

    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    r = pl->hurt(pos, flag, FX32_CONST(12), 1, 0, 1);
    if (r == 0)
        return r;
    m_timer = JANGO_HANDLE_CYLINDER_HIT_TIMER_FRAMES;
    return change_state(s_circle_state);
}

int daJango_c::change_target()
{
    daPly_c* player;
    FxVec3 node;
    FxVec3 best;
    FxVec3 ppos;
    int i;
    int best_idx;
    int best_dist;

    m_path_pick_tick++;
    m_path_pick_tick &= JANGO_PATH_PICK_PERIOD - 1;
    if (m_path_pick_tick != 0)
        return 0;

    player = closest_player();
    PathRef path;
    path.from_id(mPathId);

    best_idx = 0;
    node.x = best_idx;
    node.y = best_idx;
    node.z = best_idx;
    best.x = best_idx;
    best.y = best_idx;
    best.z = best_idx;

    if (player != 0) {
        int* pp = &player->m_pos.x;
        ppos.x = *pp;
        i = best_idx;
        ppos.y = pp[1];
        best_dist = FX32_CONST(65536);
        ppos.z = pp[2];
        while (i < JANGO_NUM_PATH_NODES) {
            path.get_node(node, i);
            if (best_dist > vec3_horz_dist(&node, &ppos)) {
                best_idx = i;
                best_dist = vec3_horz_dist(&node, &ppos);
                best = node;
            }
            i = i + 1;
        }
    }

    if (vec3_horz_dist(&best, &m_path_node_pos) == 0)
        return 0;

    if (g_current_sublevel == SUBLEVEL_DESERT_LAND) {
        m_rise_to_far_node = 0;
        if (m_path_node_index == (best_idx ^ (JANGO_NUM_PATH_NODES / 2)))
            m_rise_to_far_node = 1;
    }
    m_path_node_index = best_idx;
    return 1;
}

void daJango_c::update_circle_velocity()
{
    FxVec3 axes[2];
    axes[0].z = 0;
    axes[0].x = 0;
    axes[0].y = 0;
    axes[0].z = 0;
    axes[1].x = 0;
    axes[1].y = 0;
    axes[1].z = 0;
    axes[0].x = 0;
    axes[0].y = 0;
    axes[0].z = FX32_CONST(20);
    if (m_carried_item == CARRIES_NO_STAR && m_held_actor_id == 0) {
        if (m_timer == 0) {
            m_prev_angle.y -= DEG(1.40625);
        }
        axes[0].z = FX32_CONST(40);
    }
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
    MTX_MultVec43(&axes[0], &g_scratch_mtx, &m_speed);
}

ModelFileRef g_jango_model_file(ASSET_JANGO_BMD);
AnimationFileRef g_jango_attack_animation_file(ASSET_JANGO_ATTACK_BCA);
AnimationFileRef g_jango_damage_animation_file(ASSET_JANGO_DAMAGE_BCA);
AnimationFileRef g_jango_fly_animation_file(ASSET_JANGO_FLY_BCA);

jango_pmf s_fly_path_state[2] = {
    &daJango_c::enter_fly_path_state,
    &daJango_c::update_fly_path_state,
};

jango_pmf s_circle_state[2] = {
    &daJango_c::enter_circle_state,
    &daJango_c::update_circle_state,
};

JangoSwoopRec s_swoop_state;

jango_pmf s_hurt_state[2] = {
    &daJango_c::enter_hurt_state,
    &daJango_c::update_hurt_state,
};

jango_pmf s_rise_state[2] = {
    &daJango_c::enter_rise_state,
    &daJango_c::update_rise_state,
};
