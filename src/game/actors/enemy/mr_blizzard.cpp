enum DaSnowmanCAssetId {
    ASSET_SNOWMAN_JUMP_ED_BCA = 0x041e,
    ASSET_SNOWMAN_JUMP_ST_BCA = 0x041f,
    ASSET_SNOWMAN_MODEL_BMD = 0x0420,
    ASSET_SNOWMAN_SLEEP_BCA = 0x0421,
    ASSET_SNOWMAN_THROW_BCA = 0x0422,
    ASSET_SNOWMAN_WAIT_BCA = 0x0423,
    ASSET_SNOW_BALL_BMD = 0x0424
};

#pragma defer_codegen off

#include "game/game_common.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actors/enemy/mr_blizzard.h"
#include "engine/file/shared_file_ref.h"
#include "engine/path/path_cursor.h"
#include "engine/save/save_file.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/actor/enemy_defeat_ids.h"

#define SNOWMAN_SQUASH_STEP 0x50

#define SNOWMAN_FLAGS_BASE 0x10000000

#define SNOWMAN_HURT_DAMAGE 2
#define SNOWMAN_EXTRA_COIN_COUNT 2

#define SNOWMAN_ROTATE_TOWARD_PLAYER_TIMER_FRAMES_LIMIT 40
#define SNOWMAN_STATE_MELT_EXECUTE_STATE_TIMER_FRAMES 20
#define SNOWMAN_STATE_DEATH_EXECUTE_TIMER_FRAMES_LIMIT 40
#define SNOWMAN_STATE_SPAWN_SNOWBALL_ENTER_STATE_TIMER_FRAMES 100
#define SNOWMAN_STATE_ROTATE_ENTER_STATE_TIMER_FRAMES 20
#define SNOWMAN_STATE_WALK_ENTER_STATE_TIMER_FRAMES 10

#define SNOWMAN_PATH_ID_PARAM_MASK 0xff

#define SNOWMAN_POS_SHIFT 3

#define SNOWMAN_SHADOW_ALPHA 15
#define SNOWMAN_CAP_SPIN_MASK 0xf
#define SNOWMAN_DEATH_SOUND_PENDING 2
#define SNOWMAN_SINK_STEP 0x199
#define SNOWMAN_THROW_FRAME 10
#define SNOWMAN_WALK_STEP_PRE_JUMP 1
#define SNOWMAN_WALK_STEP_AIRBORNE 2
#define SNOWMAN_WALK_NUM_STEPS 0xb
#define SNOWMAN_NUM_CAP_BONE 5
#define SNOWMAN_CAP_MATERIAL 2
#define SNOWMAN_KILL_MODE 3
#define SNOWMAN_CAP_SPAWN_FALL 0xc
#define SNOWMAN_PARAM_KIND_MASK 0xff00
#define SNOWMAN_NO_VALUE 0xff

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_CLIP_RENDER 0x2

#define SNOWMAN_TYPE_CAP_WEARER 2
#define SNOWMAN_TYPE_WATCHER 3

#define CAP_PHASE_CHECK 0
#define CAP_PHASE_CAP_LOST 1
#define CAP_PHASE_WAIT_LOSS 2

namespace CoreLib {
s16 atan2(s32, s32);
}

enum {
    PLAYER_ID = 0xbf,
    SNOWMAN_ID = 0xdf,
    SNOWBALL_ID = 0xe0,
    MARIO_CAP_ID = 0x10d
};

enum {
    SPAWN_CAP_WEARER = 0x200,
    SPAWN_WATCHER = 0x300
};

struct DaSnowmanTurnRate {
    s16 divisor;
    s16 band;
    s16 max_step;
};
extern DaSnowmanTurnRate s_turn_params[2];
extern "C" int angle_delta(int a, int b);
void play_bank3_sound_at_position(unsigned int a, const FxVec3* p);

struct SnowmanCylinderOffset {
    fx32 x, y, z;
};
extern SnowmanCylinderOffset s_cylinder_offset;
extern unsigned char g_num_players;
extern daPly_c* g_players[];
extern union Mat4x3 g_scratch_mtx;

typedef char DaSnowmanStateSizeMustBe0x10[sizeof(daSnowman_c::MachineState) == 0x10 ? 1 : -1];

extern ModelFileRef g_snow_ball_model_file;
extern ModelFileRef g_snowman_model_model_file;
extern AnimationFileRef g_snowman_wait_animation_file;
extern AnimationFileRef g_snowman_throw_animation_file;
extern AnimationFileRef g_snowman_sleep_animation_file;
extern AnimationFileRef g_snowman_jump_st_animation_file;
extern AnimationFileRef g_snowman_jump_ed_animation_file;

extern daSnowman_c::MachineState s_rotate_state;
extern daSnowman_c::MachineState s_melt_state;
extern daSnowman_c::MachineState s_spawn_snowball_state;
extern daSnowman_c::MachineState s_throw_snowball_state;
extern daSnowman_c::MachineState s_snowman_walk_state;
extern daSnowman_c::MachineState s_burrow_state;
extern daSnowman_c::MachineState s_hop_state;
extern daSnowman_c::MachineState s_hide_unhide_state;
extern daSnowman_c::MachineState s_death_state;
extern daSnowman_c::MachineState s_rise_from_ground_state;

static inline int IsPlayer(dActor_c* a)
{
    return a->actor_id_value == PLAYER_ID;
}

daSnowman_c::~daSnowman_c()
{ }

void daSnowman_c::release_held_objects()
{
    dActor_c* a;
    unsigned int id = this->m_snowball_id;
    if (id) {
        a = dActor_c::find_with_id(id);
        if (a) {
            a->m_vert_accel = -FX32_CONST(2);
            a->m_terminal_velocity = -FX32_CONST(40);
            this->m_snowball_id = 0;
        }
    }
    id = this->m_cap_unique_id;
    if (id) {
        a = dActor_c::find_with_id(id);
        if (a) {
            a->m_vert_accel = -FX32_CONST(2);
            unsigned int rv
                    = ((unsigned int)random_int_internal(&g_actor_rng.value) >> 8) & SNOWMAN_CAP_SPIN_MASK;
            a->m_prev_angle.x = 0;
            a->m_prev_angle.y = rv << 0xc;
            a->m_prev_angle.z = 0;
            a->m_speed.x = 0;
            a->m_speed.y = FX32_CONST(20);
            a->m_speed.z = 0;
            a->m_horz_speed = FX32_CONST(10);
            a->m_carry_matrix = 0;
        }
        sound_play_bank2_2_d(NCS_SE_SYS_SMALL_HAPPY);
        this->m_cap_unique_id = 0;
    }
    if (this->m_type == SNOWMAN_TYPE_CAP_WEARER) {
        dActor_c::spawn(SNOWMAN_ID, SPAWN_WATCHER, this->m_home_pos, 0, this->m_area_id, -1);
    }
}

void daSnowman_c::rotate_toward_player(int idx)
{
    daPly_c* player;
    struct FxVec3 v;
    short ang;
    int lim;

    player = this->closest_non_vanish_player();
    if (player == 0)
        return;

    {
        int* pp = &player->m_pos.x;
        int py = pp[1];
        int pz = pp[2];
        v.x = pp[0];
        v.y = py;
        v.z = pz;
    }
    ang = vec3_horz_angle(&this->m_pos, &v);

    approach_angle(
            &this->m_prev_angle.y,
            ang,
            s_turn_params[idx].divisor,
            s_turn_params[idx].band,
            s_turn_params[idx].max_step
    );

    if (idx != 1) {
        this->m_init_angle_y = 0;
        this->m_timer = 0;
    } else if (angle_delta(ang, this->m_angle.y) > DEG(2.8125)) {
        lim = -FX32_CONST(2);
        this->m_init_angle_y -= DEG(1.40625);
        if (this->m_init_angle_y < lim) {
            this->m_init_angle_y = lim;
            this->m_timer++;
            if (this->m_timer > SNOWMAN_ROTATE_TOWARD_PLAYER_TIMER_FRAMES_LIMIT) {
                this->m_step = this->m_angle.y - ang;
                set_state(&s_death_state);
                return;
            }
        }
    } else {
        this->m_timer = 0;
        approach_angle(&this->m_init_angle_y, 0, 1, DEG(7.03125), DEG(7.03125));
    }

    approach_angle(
            &this->m_angle.x,
            this->m_init_angle_y,
            s_turn_params[idx].divisor,
            s_turn_params[idx].band,
            s_turn_params[idx].max_step
    );
    this->m_angle.y = this->m_prev_angle.y;
}

void daSnowman_c::check_attacks()
{
    FxVec3 v;
    v.x = s_cylinder_offset.x;
    v.y = s_cylinder_offset.y;
    v.z = s_cylinder_offset.z;
    this->md_cc_ac_pos_c.set_pos_relative_to_actor(v);

    u32 id = this->md_cc_ac_pos_c.other_owner;
    if (id == 0)
        return;
    daPly_c* found = (daPly_c*)dActor_c::find_with_id(id);
    if (found == 0)
        return;

    int hit;
    s32 flags = this->md_cc_ac_pos_c.hit_flags;
    hit = 0;

    if (flags & DCC_EGG) {
        this->m_death_state = ENEMY_DEATH_PUNCH;
        kill_by_attack(found, 0);
        this->m_prev_angle.y = (this->horz_angle_to_c_player() + DEG(180));
        hit = 1;
    }
    if (flags & DCC_FIRE) {
        play_bank3_sound_at_position(NCS_SE_SCT_SNM_DOWN, &this->m_cam_space_pos);
        hit = 1;
        set_state(&s_melt_state);
    }
    if (IsPlayer(found)) {
        if (found->m_is_vanish != 0)
            return;
        if (found->m_is_metal == 1) {
            this->m_death_state = ENEMY_DEATH_PUNCH;
            kill_by_attack(found, 0);
            this->m_prev_angle.y = (this->horz_angle_to_c_player() + DEG(180));
            hit = 1;
        }
        if (flags & DCC_MEGA_CHARACTER) {
            Vector316 vv;
            vv.x = -FX32_CONST(1.125);
            vv.y = 0;
            vv.z = 0;
            kill_by_invincible_char(vv, *found, 0);
            play_bank3_sound_at_position(NCS_SE_SCT_HIT_SMALL, &this->m_cam_space_pos);
            hit = 1;
        }
        if ((flags & DCC_PUNCH) && found->create_param == PLAYER_CHAR_WARIO) {
            this->m_death_state = ENEMY_DEATH_PUNCH;
            kill_by_attack(found, 0);
            this->m_death_sound = SNOWMAN_DEATH_SOUND_PENDING;
            this->m_prev_angle.y = (this->horz_angle_to_c_player() + DEG(180));
            hit = 1;
        }
        if (hit == 0) {
            FxVec3 hv;
            hv = this->m_pos;
            found->hurt(hv, SNOWMAN_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
        }
    }
    if (hit != 1)
        return;
    release_held_objects();
}

int daSnowman_c::find_closest_player_dist()
{
    int min = FX32_CONST(10000);
    int i = 0;
    FxVec3 v;
    this->m_closest_player_idx = -1;
    if ((int)g_num_players > 0) {
        do {
            daPly_c* obj = g_players[i];
            if (obj != 0) {
                int dist;
                int* s = &obj->m_pos.x;
                v.x = s[0];
                v.y = s[1];
                v.z = s[2];
                dist = vec3_dist(&this->m_pos, &v);
                if (i == 0) {
                    min = dist;
                    this->m_closest_player_idx = 0;
                } else if (dist < min) {
                    min = dist;
                    this->m_closest_player_idx = i;
                }
            }
            i++;
        } while (i < g_num_players);
    }
    return min;
}

int daSnowman_c::state_melt_execute()
{
    FxVec3 v;
    if (this->m_type != 0 || this->m_with_mesh_clsn.is_on_ground() != 0) {
        approach_linear(this->m_scale.x, FX32_CONST(1.4375), SNOWMAN_SQUASH_STEP);
        approach_linear(this->m_scale.z, FX32_CONST(1.4375), SNOWMAN_SQUASH_STEP);
        approach_linear(this->m_scale.y, 0, SNOWMAN_SQUASH_STEP);
        approach_linear(this->m_sink_offset_y, -FX32_CONST(4), SNOWMAN_SINK_STEP);

        if (this->m_state_timer == 0)
            this->m_state_timer = SNOWMAN_STATE_MELT_EXECUTE_STATE_TIMER_FRAMES;
        if (this->m_scale.y < SNOWMAN_SQUASH_STEP) {
            if (this->m_cap_phase == CAP_PHASE_CHECK) {
                v.x = this->m_pos.x;
                v.y = this->m_pos.y;
                v.z = this->m_pos.z;
                spawn_coins(v, this->m_extra_coin_count + 1, FX32_CONST(10), 0);
            }
            release_held_objects();
            this->kill_and_track_in_death_table();
        }
    }
    return 1;
}

int daSnowman_c::state_melt_enter()
{
    this->m_init_angle_y = 0;
    this->m_timer = 0;
    this->m_state_timer = 0;
    if (this->m_type == 0)
        this->m_vert_accel = -FX32_CONST(2);
    if (this->m_cap_unique_id != 0) {
        dActor_c* a = dActor_c::find_with_id(this->m_cap_unique_id);
        if (a != 0) {
            a->m_vert_accel = -FX32_CONST(2);
            int rv = ((unsigned int)random_int_internal(&g_actor_rng.value) >> 8) & SNOWMAN_CAP_SPIN_MASK;
            a->m_prev_angle.x = 0;
            a->m_prev_angle.y = rv << 0xc;
            a->m_prev_angle.z = 0;
            a->m_horz_speed = FX32_CONST(10);
            a->m_speed.x = 0;
            a->m_speed.y = FX32_CONST(20);
            a->m_speed.z = 0;
            a->m_carry_matrix = 0;
        }
        sound_play_bank2_2_d(NCS_SE_SYS_SMALL_HAPPY);
        this->m_cap_unique_id = 0;
    }
    if (this->m_type == SNOWMAN_TYPE_CAP_WEARER)
        dActor_c::spawn(SNOWMAN_ID, SPAWN_WATCHER, this->m_home_pos, 0, this->m_area_id, -1);
    return 1;
}

int daSnowman_c::state_death_execute()
{
    FxVec3 v;

    if (this->m_step > 0)
        this->m_init_angle_y -= DEG(2.8125);
    else
        this->m_init_angle_y += DEG(2.8125);

    this->m_prev_angle.y += this->m_init_angle_y;
    approach_angle(&this->m_angle.x, -DEG(56.25), 1, DEG(7.03125), DEG(7.03125));
    this->m_timer++;
    if (this->m_timer > SNOWMAN_STATE_DEATH_EXECUTE_TIMER_FRAMES_LIMIT) {
        if (this->m_cap_phase == CAP_PHASE_CHECK) {
            v.x = this->m_pos.x;
            v.y = this->m_pos.y;
            v.z = this->m_pos.z;
            spawn_coins(v, this->m_extra_coin_count + 1, FX32_CONST(10), 0);
        }
        release_held_objects();
        this->kill_and_track_in_death_table();
    }
    return 1;
}

int daSnowman_c::state_death_enter()
{
    int id = this->m_snowball_id;
    if (id != 0) {
        dActor_c* a = dActor_c::find_with_id(id);
        if (a != 0) {
            a->m_vert_accel = -FX32_CONST(2);
            a->m_terminal_velocity = -FX32_CONST(40);
            this->m_snowball_id = 0;
        }
    }
    play_bank3_sound_at_position(NCS_SE_SCT_SNM_DOWN, &this->m_cam_space_pos);
    this->m_init_angle_y = 0;
    this->m_timer = 0;
    return 1;
}

int daSnowman_c::state_burrow_execute()
{
    struct FxVec3 pos;
    int t;

    pos = this->m_home_pos;
    this->mParticleID1
            = ParticleFx::EffectSystem::New(this->mParticleID1, PTCL_SNOWMAN_SINK_A, pos.x, pos.y, pos.z, 0, 0);
    pos.y = pos.y + FX32_CONST(30);
    this->m_particle_id2
            = ParticleFx::EffectSystem::New(this->m_particle_id2, PTCL_SNOWMAN_SINK_B, pos.x, pos.y, pos.z, 0, 0);

    if (this->m_home_pos.y > this->m_pos.y) {
        approach_angle(&this->m_angle.x, this->m_init_angle_y, 1, DEG(22.5), DEG(22.5));
    }
    t = this->m_home_pos.y - FX32_CONST(280);
    if (t > this->m_pos.y) {
        this->m_pos.y = t;
        this->m_speed.y = 0;
        this->m_vert_accel = 0;
        set_state(&s_hide_unhide_state);
    }
    this->m_prev_angle.y += DEG(45);
    this->m_angle.y = this->m_prev_angle.y;
    return 1;
}

int daSnowman_c::state_burrow_enter()
{
    unsigned int id = this->m_snowball_id;
    if (id != 0) {
        dActor_c* a = dActor_c::find_with_id(id);
        if (a != 0) {
            a->m_vert_accel = -FX32_CONST(2);
            a->m_terminal_velocity = -FX32_CONST(40);
            this->m_snowball_id = 0;
        }
    }
    this->m_speed.y = FX32_CONST(10);
    this->m_vert_accel = -FX32_CONST(4);
    this->m_init_angle_y = 0;
    this->m_anm_model.set_anim((BCAFile*)g_snowman_sleep_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daSnowman_c::state_throw_snowball_execute()
{
    FxVec3 in, out, v[2];
    dActor_c* target;
    daPly_c* player;

    if (this->m_snowball_id != 0) {
        target = dActor_c::find_with_id(this->m_snowball_id);
        if (target != 0) {
            target->m_pos.x = this->m_hand_pos.x;
            target->m_pos.y = this->m_hand_pos.y;
            target->m_pos.z = this->m_hand_pos.z;
            if (this->m_anm_model.will_hit_frame(SNOWMAN_THROW_FRAME) != 0) {
                in.x = 0;
                in.y = 0;
                in.z = FX32_CONST(30);
                out.x = 0;
                out.y = 0;
                out.z = 0;
                v[0].x = 0;
                v[0].y = 0;
                v[0].z = 0;
                player = this->closest_player();
                if (player != 0) {
                    int angle;
                    int* q = &player->m_pos.x;
                    v[1].x = q[0];
                    v[1].y = q[1];
                    v[1].z = q[2];
                    v[0].x = v[1].x - this->m_hand_pos.x;
                    v[0].y = v[1].y - this->m_hand_pos.y;
                    v[0].z = v[1].z - this->m_hand_pos.z;
                    angle = CoreLib::atan2(v[0].x, v[0].z);
                    matrix4_x3_from_rotation_y(&g_scratch_mtx, angle);
                    matrix4_x3_apply_in_place_to_rotation_x(
                            &g_scratch_mtx, (-CoreLib::atan2(v[0].y, vec3_horz_len(&v[0])))
                    );
                    MTX_MultVec43(&in, &g_scratch_mtx, &out);
                }
                out.y += FX32_CONST(20);
                target->m_speed.x = out.x;
                target->m_speed.y = out.y;
                target->m_speed.z = out.z;
                target->m_vert_accel = -FX32_CONST(2);
                this->m_snowball_id = 0;
            }
        }
    }
    if (this->m_anm_model.finished() != 0) {
        set_state(&s_rotate_state);
    }
    return 1;
}

int daSnowman_c::state_throw_snowball_enter()
{
    this->m_anm_model.set_anim(
            (BCAFile*)g_snowman_throw_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    return 1;
}

int daSnowman_c::state_spawn_snowball_execute()
{
    dActor_c* ball = dActor_c::find_with_id(this->m_snowball_id);
    if (ball != 0 && ball->m_vert_accel == 0) {
        rotate_toward_player(1);
        ball->m_pos.x = this->m_hand_pos.x;
        ball->m_pos.y = this->m_hand_pos.y;
        ball->m_pos.z = this->m_hand_pos.z;
    }

    if (this->m_state_timer == 0) {
        set_state(&s_throw_snowball_state);
        return 1;
    }

    if (find_closest_player_dist() > FX32_CONST(800)) {
        set_state(&s_burrow_state);
    }
    return 1;
}

int daSnowman_c::state_spawn_snowball_enter()
{
    dActor_c* a = dActor_c::spawn(SNOWBALL_ID, 0, this->m_hand_pos, 0, this->m_area_id, -1);
    if (a)
        this->m_snowball_id = a->unique_id;
    this->m_state_timer = SNOWMAN_STATE_SPAWN_SNOWBALL_ENTER_STATE_TIMER_FRAMES;
    this->m_step = 0;
    return 1;
}

int daSnowman_c::state_rotate_execute()
{
    rotate_toward_player(0);
    if (this->m_state_timer == 0)
        set_state(&s_spawn_snowball_state);
    if (find_closest_player_dist() > FX32_CONST(800))
        set_state(&s_burrow_state);
    return 1;
}

int daSnowman_c::state_rotate_enter()
{
    this->m_anm_model.set_anim((BCAFile*)g_snowman_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    if (this->m_type == SNOWMAN_TYPE_CAP_WEARER)
        this->m_flags = SNOWMAN_FLAGS_BASE | ACTOR_FLAG_SPAWN_IF_DEAD | MFLAG_CLIP_RENDER;
    else
        this->m_flags = SNOWMAN_FLAGS_BASE | MFLAG_CLIP_RENDER;
    this->m_state_timer = SNOWMAN_STATE_ROTATE_ENTER_STATE_TIMER_FRAMES;
    return 1;
}

int daSnowman_c::state_rise_from_ground_execute()
{
    if (this->m_speed.y < 0) {
        if (this->m_home_pos.y > this->m_pos.y) {
            this->m_speed.y = 0;
            this->m_vert_accel = 0;
            this->m_pos.y = this->m_home_pos.y;
            set_state(&s_rotate_state);
        }
    }
    rotate_toward_player(0);
    return 1;
}

int daSnowman_c::state_rise_from_ground_enter()
{
    struct FxVec3 pos;

    this->m_speed.y = FX32_CONST(60);
    this->m_vert_accel = -FX32_CONST(4);
    play_bank3_sound_at_position(NCS_SE_SCT_SNM_APPEAR, &this->m_cam_space_pos);
    pos.x = this->m_home_pos.x;
    pos.y = this->m_home_pos.y;
    pos.z = this->m_home_pos.z;
    this->mParticleID1
            = ParticleFx::EffectSystem::New(this->mParticleID1, PTCL_SNOWMAN_RISE_A, pos.x, pos.y, pos.z, 0, 0);
    pos.y = pos.y + FX32_CONST(30);
    this->m_particle_id2
            = ParticleFx::EffectSystem::New(this->m_particle_id2, PTCL_SNOWMAN_RISE_B, pos.x, pos.y, pos.z, 0, 0);
    return 1;
}

int daSnowman_c::state_hide_unhide_execute()
{
    if (find_closest_player_dist() < FX32_CONST(600))
        set_state(&s_rise_from_ground_state);
    return 1;
}

int daSnowman_c::state_hide_unhide_enter()
{
    int v = this->m_type;
    if (v != SNOWMAN_TYPE_CAP_WEARER && v != SNOWMAN_TYPE_WATCHER) {
        this->m_flags = MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER;
    } else if (v == SNOWMAN_TYPE_CAP_WEARER) {
        this->m_flags = MFLAG_CLIP_RENDER | ACTOR_FLAG_SPAWN_IF_DEAD;
    }
    this->m_anm_model.set_anim((BCAFile*)g_snowman_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daSnowman_c::state_hop_execute()
{
    struct FxVec3 node;
    struct FxVec3 diff;
    struct FxVec3 scaled;
    int len;

    if (this->m_with_mesh_clsn.is_on_ground()) {
        play_bank3_sound_at_position(NCS_SE_SCT_NOK_WALK, &this->m_cam_space_pos);
        set_state(&s_snowman_walk_state);
        this->m_anm_model.set_anim(
                (BCAFile*)g_snowman_jump_ed_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
        );
        return 1;
    }

    PathRef p;
    p.from_id(this->mPathId);
    p.get_node(node, this->m_path_node_index);
    node.y = this->m_pos.y;
    vec3_sub(&diff, &this->m_pos, &node);
    len = VEC_Mag(&diff);
    approach_angle(&this->m_prev_angle.y, vec3_horz_angle(&this->m_pos, &node), 1, DEG(22.5), DEG(7.03125));
    if (len == 0 || len <= this->m_hop_step)
        return 1;
    {
        int q = FX_Div(this->m_hop_step, len);
        vec3_mul_scalar(&scaled, &diff, q);
        VEC_Subtract(&this->m_pos, &scaled, &this->m_pos);
    }
    return 1;
}

int daSnowman_c::state_hop_enter()
{
    return 1;
}

int daSnowman_c::state_walk_execute()
{
    struct FxVec3 node;

    if (this->m_state_timer == 0) {
        if (this->m_step == SNOWMAN_WALK_STEP_PRE_JUMP) {
            this->m_speed.y = FX32_CONST(20);
            this->m_vert_accel = -FX32_CONST(4);
            this->m_step = SNOWMAN_WALK_STEP_AIRBORNE;
            play_bank3_sound_at_position(NCS_SE_SCT_SNM_JUMP, &this->m_cam_space_pos);
        }

        PathRef p;
        p.from_id(this->mPathId);
        p.get_node(node, this->m_path_node_index);
        approach_angle(
                &this->m_prev_angle.y, vec3_horz_angle(&this->m_pos, &node), 1, DEG(22.5), DEG(7.03125)
        );

        if (angle_delta(this->m_prev_angle.y, vec3_horz_angle(&this->m_pos, &node)) < DEG(1.40625)
            && this->m_with_mesh_clsn.is_on_ground()) {
            int st = this->m_step;
            if (st != 0) {
                if (st == SNOWMAN_WALK_STEP_PRE_JUMP)
                    play_bank3_sound_at_position(NCS_SE_SCT_NOK_WALK, &this->m_cam_space_pos);
                this->m_step++;
                if (this->m_step < SNOWMAN_WALK_NUM_STEPS)
                    return 1;
            }
            this->m_step = 0;
            this->m_speed.y = FX32_CONST(58);
            this->m_vert_accel = -FX32_CONST(4);
            this->m_anm_model.set_anim(
                    (BCAFile*)g_snowman_jump_st_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
            play_bank3_sound_at_position(NCS_SE_SCT_SNM_JUMP, &this->m_cam_space_pos);
            set_state(&s_hop_state);
        }
    }
    return 1;
}

int daSnowman_c::state_walk_enter()
{
    struct FxVec3 node;
    struct FxVec3 diff;
    int len;

    PathRef pp;
    pp.from_id(this->mPathId);
    pp.get_node(node, this->m_path_node_index);
    node.y = this->m_pos.y;
    vec3_sub(&diff, &this->m_pos, &node);
    len = VEC_Mag(&diff);
    this->m_hop_step = FX32_CONST(10);
    this->m_step = 0;
    if (len == 0 || len <= this->m_hop_step) {
        this->m_pos.x = node.x;
        this->m_pos.y = node.y;
        this->m_pos.z = node.z;
        this->m_path_node_index++;
        if (this->m_path_node_index >= this->m_path_node_count)
            this->m_path_node_index = 0;
        this->m_step = 1;
    }
    this->m_state_timer = SNOWMAN_STATE_WALK_ENTER_STATE_TIMER_FRAMES;
    this->m_anm_model.set_anim((BCAFile*)g_snowman_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daSnowman_c::set_state(MachineState* state)
{
    this->m_state = state;
    if (this->m_state->enter == 0)
        return 1;
    return (this->*this->m_state->enter)();
}

void daSnowman_c::update_model_matrices()
{
    FxVec3 src, dst;
    int t;
    dActor_c* actor;

    this->m_anm_model.update_verts();

    src.x = this->m_pos.x;
    t = this->m_pos.y;
    src.y = t;
    src.z = this->m_pos.z;
    src.y = t + this->m_sink_offset_y;
    vec3_asr(&dst, &src, SNOWMAN_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, dst.x, dst.y, dst.z);

    matrix4_x3_apply_in_place_to_rotation_xyz_ext(
            &g_scratch_mtx, this->m_angle.x, this->m_angle.y, this->m_angle.z
    );
    this->m_anm_model.mat4x3 = g_scratch_mtx;

    if (this->m_cap_unique_id != 0) {
        this->m_cap_pos.x = 0;
        this->m_cap_pos.y = 0;
        this->m_cap_pos.z = 0;
        actor = dActor_c::find_with_id(this->m_cap_unique_id);
        if (actor != 0) {
            MTX_Concat43(
                    &this->m_anm_model.data.transforms[SNOWMAN_NUM_CAP_BONE],
                    &this->m_anm_model.mat4x3,
                    &this->m_cap_matrix
            );

            this->m_cap_pos.x = g_scratch_mtx.t.x;
            this->m_cap_pos.y = g_scratch_mtx.t.y;
            this->m_cap_pos.z = g_scratch_mtx.t.z;
            this->m_cap_pos.x <<= 3;
            this->m_cap_pos.y <<= 3;
            this->m_cap_pos.z <<= 3;
            actor->m_pos.x = this->m_cap_pos.x;
            actor->m_pos.y = this->m_cap_pos.y;
            actor->m_pos.z = this->m_cap_pos.z;

            matrix4_x3_from_translation(&g_scratch_mtx, 0, FX32_CONST(4), 0);
            matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, 0, DEG(45), 0);
            MTX_Concat43(&g_scratch_mtx, &this->m_cap_matrix, &this->m_cap_matrix);
            actor->m_carry_matrix = &this->m_cap_matrix;
        }
    }

    this->m_hand_pos.x = 0;
    this->m_hand_pos.y = 0;
    this->m_hand_pos.z = 0;
    g_scratch_mtx = this->m_anm_model.mat4x3;
    MTX_Concat43(&this->m_anm_model.data.transforms[3], &g_scratch_mtx, &g_scratch_mtx);
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, FX32_CONST(12), -FX32_CONST(1), 0);

    this->m_hand_pos.x = g_scratch_mtx.t.x;
    this->m_hand_pos.y = g_scratch_mtx.t.y;
    this->m_hand_pos.z = g_scratch_mtx.t.z;
    this->m_hand_pos.x <<= 3;
    this->m_hand_pos.y <<= 3;
    this->m_hand_pos.z <<= 3;

    if (this->m_type != 0)
        return;

    matrix4_x3_from_translation(
            &g_scratch_mtx, this->m_pos.x >> 3, (this->m_pos.y - FX32_CONST(14)) >> 3, this->m_pos.z >> 3
    );
    this->m_shadow_matrix = g_scratch_mtx;
    drop_shadow_rad_height(
            this->m_shadow_model,
            this->m_shadow_matrix,
            FX32_CONST(120),
            FX32_CONST(200),
            SNOWMAN_SHADOW_ALPHA
    );
}

int daSnowman_c::cleanup_resources()
{
    g_snow_ball_model_file.release();
    g_snowman_model_model_file.release();
    g_snowman_wait_animation_file.release();
    g_snowman_throw_animation_file.release();
    g_snowman_sleep_animation_file.release();
    g_snowman_jump_st_animation_file.release();
    g_snowman_jump_ed_animation_file.release();
    return 1;
}

void daSnowman_c::on_pending_destroy()
{ }

int daSnowman_c::render()
{
    int s = m_type;
    if (s == SNOWMAN_TYPE_WATCHER)
        return 1;
    if (s == SNOWMAN_TYPE_CAP_WEARER) {
        if (m_cap_unique_id)
            m_anm_model.hide_material(0, SNOWMAN_CAP_MATERIAL);
        else
            m_anm_model.show_material(0, SNOWMAN_CAP_MATERIAL);
    }
    m_anm_model.dExtSimpleModel_c::render(&m_scale);
    return 1;
}

int daSnowman_c::behavior()
{
    daPly_c* p;
    dActor_c* cap;
    if (m_type == SNOWMAN_TYPE_WATCHER) {
        switch (m_cap_phase) {
            case CAP_PHASE_CHECK:
                if (SaveImage::has_player_lost_cap())
                    m_cap_phase = CAP_PHASE_CAP_LOST;
                else
                    m_cap_phase = CAP_PHASE_WAIT_LOSS;
                break;
            case CAP_PHASE_CAP_LOST:
                if (!SaveImage::has_player_lost_cap())
                    m_cap_phase = CAP_PHASE_WAIT_LOSS;
                break;
            case CAP_PHASE_WAIT_LOSS:
                if (SaveImage::has_player_lost_cap())
                    m_type = SNOWMAN_TYPE_CAP_WEARER;
                break;
        }
        return 1;
    }
    if (update_kill_by_invincible_char(m_with_mesh_clsn, m_anm_model, SNOWMAN_KILL_MODE))
        return 1;
    if (m_death_state != ENEMY_DEATH_NONE) {
        if (update_death(m_with_mesh_clsn) && m_type == SNOWMAN_TYPE_CAP_WEARER) {
            dActor_c::spawn(SNOWMAN_ID, SPAWN_WATCHER, m_home_pos, 0, m_area_id, -1);
            m_type = 0;
        }
        if (m_death_state == ENEMY_DEATH_NONE && m_death_sound != 0) {
            play_bank3_sound_at_position(NCS_SE_SCT_DISAPPEAR, &m_cam_space_pos);
            m_death_sound = 0;
        }
        update_model_matrices();
        return 1;
    }
    if (m_type == SNOWMAN_TYPE_CAP_WEARER && m_state != &s_death_state && m_state != &s_melt_state
        && SaveImage::has_player_lost_cap() && m_cap_unique_id == 0) {
        p = closest_player();
        if (p != 0) {
            int param = SNOWMAN_CAP_SPAWN_FALL;
            param = param | (p->m_character << 8);
            cap = dActor_c::spawn(MARIO_CAP_ID, param, m_pos, 0, m_area_id, -1);
            if (cap != 0) {
                cap->set_ranges(FX32_CONST(100), FX32_CONST(200), FX32_CONST(4096), FX32_CONST(4096));
                m_cap_unique_id = cap->unique_id;
            }
        }
    }
    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    m_angle.z = m_prev_angle.z;
    dec_if_above0_short(&m_state_timer);
    if (m_state->execute != 0)
        (this->*m_state->execute)();
    update_pos(&md_cc_ac_pos_c);
    if (m_type == 0)
        update_wm_clsn(m_with_mesh_clsn, 0);
    update_model_matrices();
    if (m_state != &s_hide_unhide_state && m_state != &s_burrow_state && m_state != &s_death_state
        && m_state != &s_melt_state)
        check_attacks();
    md_cc_ac_pos_c.clear();
    {
        p = closest_player();
        if (p != 0 && p->m_is_vanish == 0)
            md_cc_ac_pos_c.refresh_frame();
    }
    m_anm_model.speed = FX32_ONE;
    m_anm_model.advance();
    return 1;
}

int daSnowman_c::init_resources()
{
    FxVec3 v;

    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_snowman_model_model_file), 1, -1);
    dExtSimpleModel_c::load_file(g_snow_ball_model_file);
    m_shadow_model.init_cylinder();
    dExtFrameCtrl_c::load_file(g_snowman_wait_animation_file);
    dExtFrameCtrl_c::load_file(g_snowman_throw_animation_file);
    dExtFrameCtrl_c::load_file(g_snowman_sleep_animation_file);
    dExtFrameCtrl_c::load_file(g_snowman_jump_st_animation_file);
    dExtFrameCtrl_c::load_file(g_snowman_jump_ed_animation_file);

    mPathId = create_param & SNOWMAN_PATH_ID_PARAM_MASK;
    m_type = ((s32)create_param & SNOWMAN_PARAM_KIND_MASK) >> 8;
    if (mPathId == SNOWMAN_NO_VALUE)
        mPathId = 0;
    if (m_type == SNOWMAN_NO_VALUE)
        m_type = 0;

    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;

    if (get_bit_in_death_table() != 0) {
        if (m_type == SNOWMAN_TYPE_CAP_WEARER) {
            if (SaveImage::has_player_lost_cap() != 0) {
                dActor_c::spawn(SNOWMAN_ID, SPAWN_CAP_WEARER, m_home_pos, 0, m_area_id, -1);
            } else {
                dActor_c::spawn(SNOWMAN_ID, SPAWN_WATCHER, m_home_pos, 0, m_area_id, -1);
            }
        }
        if (m_type != SNOWMAN_TYPE_WATCHER)
            return 0;
    }

    m_snowball_id = 0;
    m_cap_unique_id = 0;

    if (m_type == 0) {
        PathRef pp;
        pp.from_id(mPathId);
        m_path_node_count = pp.count_points();
    }

    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_terminal_velocity = -FX32_CONST(200);

    v.x = s_cylinder_offset.x;
    v.y = s_cylinder_offset.y;
    v.z = s_cylinder_offset.z;
    md_cc_ac_pos_c.init(
            this,
            v,
            FX32_CONST(60),
            FX32_CONST(150),
            DCC_CHAR_PROJECTILE | DCC_ENEMY,
            DCC_MEGA_CHARACTER | DCC_PUNCH | DCC_EGG | DCC_FIRE
    );

    m_angle.y = m_prev_angle.y;
    m_init_angle_y = m_angle.y;
    m_with_mesh_clsn.init(this, FX32_CONST(20), FX32_CONST(15), 0, 0);

    m_coin_type = ENEMY_COIN_PLAIN;
    m_extra_coin_count = SNOWMAN_EXTRA_COIN_COUNT;

    if (m_type == 0) {
        PathRef pp;
        pp.from_id(mPathId);
        pp.get_node(m_pos, m_path_node_index);
        m_path_node_index = 1;
        m_vert_accel = -FX32_CONST(2);
        m_flags = SNOWMAN_FLAGS_BASE;
        set_state(&s_snowman_walk_state);
    } else {
        m_pos.y -= FX32_CONST(280);
        set_state(&s_hide_unhide_state);
        if (m_type == SNOWMAN_TYPE_WATCHER) {
            m_coin_type = ENEMY_COIN_NONE;
            m_extra_coin_count = 0;
            m_flags = MFLAG_CLIP_RENDER;
        }
        if (m_type == SNOWMAN_TYPE_CAP_WEARER)
            m_flags = MFLAG_CLIP_RENDER | ACTOR_FLAG_SPAWN_IF_DEAD;
        else
            m_flags = MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER;
    }

    return 1;
}

s32 daSnowman_c::on_aimed_at_with_egg()
{
    return FX32_CONST(152);
}

daSnowman_c* da_snowman_c_class_init()
{
    return new daSnowman_c();
}

ModelFileRef g_snow_ball_model_file(ASSET_SNOW_BALL_BMD);
ModelFileRef g_snowman_model_model_file(ASSET_SNOWMAN_MODEL_BMD);
AnimationFileRef g_snowman_wait_animation_file(ASSET_SNOWMAN_WAIT_BCA);
AnimationFileRef g_snowman_throw_animation_file(ASSET_SNOWMAN_THROW_BCA);
AnimationFileRef g_snowman_sleep_animation_file(ASSET_SNOWMAN_SLEEP_BCA);
AnimationFileRef g_snowman_jump_st_animation_file(ASSET_SNOWMAN_JUMP_ST_BCA);
AnimationFileRef g_snowman_jump_ed_animation_file(ASSET_SNOWMAN_JUMP_ED_BCA);

daSnowman_c::MachineState s_snowman_walk_state(&daSnowman_c::state_walk_enter, &daSnowman_c::state_walk_execute);
daSnowman_c::MachineState s_hop_state(&daSnowman_c::state_hop_enter, &daSnowman_c::state_hop_execute);
daSnowman_c::MachineState
        s_hide_unhide_state(&daSnowman_c::state_hide_unhide_enter, &daSnowman_c::state_hide_unhide_execute);
daSnowman_c::MachineState s_rise_from_ground_state(
        &daSnowman_c::state_rise_from_ground_enter, &daSnowman_c::state_rise_from_ground_execute
);
daSnowman_c::MachineState s_rotate_state(&daSnowman_c::state_rotate_enter, &daSnowman_c::state_rotate_execute);
daSnowman_c::MachineState s_spawn_snowball_state(
        &daSnowman_c::state_spawn_snowball_enter, &daSnowman_c::state_spawn_snowball_execute
);
daSnowman_c::MachineState s_throw_snowball_state(
        &daSnowman_c::state_throw_snowball_enter, &daSnowman_c::state_throw_snowball_execute
);
daSnowman_c::MachineState s_burrow_state(&daSnowman_c::state_burrow_enter, &daSnowman_c::state_burrow_execute);
daSnowman_c::MachineState s_death_state(&daSnowman_c::state_death_enter, &daSnowman_c::state_death_execute);
daSnowman_c::MachineState s_melt_state(&daSnowman_c::state_melt_enter, &daSnowman_c::state_melt_execute);

SnowmanCylinderOffset s_cylinder_offset = { 0, 0x1e000, 0 };
DaSnowmanTurnRate s_turn_params[2] = { { 1, 0x1000, 0x1000 }, { 1, 0x1000, 0x1000 } };
