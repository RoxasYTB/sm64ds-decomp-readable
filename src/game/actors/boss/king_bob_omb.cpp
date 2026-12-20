#include "game/game_common.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "game/actors/boss/king_bob_omb.h"
#include "game/actor/spawn_params.h"
#include "game/actors/enemy/bob_omb.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/game_decls.h"
#include "menu/message/message_decls.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "menu/message/message_screen.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/course_random.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define KNOCKBACK_STEP_FALL 0
#define KNOCKBACK_STEP_LANDED 1

#define RETURN_STEP_LAUNCH 0
#define RETURN_STEP_FLY 1
#define RETURN_STEP_LANDED 2

#define BOUNCE_STEP_FALL 0
#define BOUNCE_STEP_BOUNCED 1

#define THROWN_STEP_FLY 0
#define THROWN_STEP_LANDED 1

#define HELD_STEP_HELD 0
#define HELD_STEP_STRUGGLE 1

#define ACTOR_PLAYER 191
#define ACTOR_BOMBHEI 206

#define BK_NUM_BOMB_SLOTS 2
#define BK_POS_SHIFT 3
#define BK_STAR_MARKER_TYPE 2
#define BK_STAR_SPAWN_HOW 4
#define BK_STAR_ID_MASK 0xf
#define BK_MAX_HEALTH 3
#define BK_TURN_DIV 5
#define BK_BONE_STOMP 6
#define BK_BONE_HAND 10
#define BK_OPACITY_FULL 0x1f
#define BK_FAST_ANIM_SPEED 2
#define BK_BLEND_FRAMES 8
#define BK_BLEND_FRAMES_SHORT 4
#define BK_DEFEATED_FRAMES 50
#define BK_CARRY_FRAMES 50
#define BK_DAMAGED_FRAMES 50
#define BK_KNOCKBACK_FRAMES 200
#define BK_BOUNCE_FRAMES 5
#define BK_WALK_STEP_SOUND_FRAMES 5
#define BK_WALK_SOUND_FRAMES 15
#define BK_SWING_SOUND_FRAMES 20
#define BK_THROW_RELEASE_FRAME 0x14
#define BK_STOMP_FRAME 0x46
#define BK_BOMB_RELEASE_FRAME 0x13
#define BK_BOMB_FUSE_FRAMES 0x78
#define BK_BOMBHEI_PARAM 2
#define BK_BOMB_TURN_DIV 0xa
#define BK_THROW_COOLDOWN_FRAMES 100
#define BK_INACTIVE_MUSIC_FRAMES 200
#define BK_SHADOW_SHRINK 0x180
#define BK_SHADOW_ALPHA 0xf
#define BK_MSG_HIT 0x95
#define BK_MSG_HIT_BASE 0x9a
#define BK_MSG_RETURN_HOME 0x94
#define BK_MSG_INTRO 0x93
#define BK_MSG_INTRO_BASE 0x96

#define BK_FLAGS_BASE 0x10000000
#define BK_FLAG_CLIP_RENDER 0x2
#define BK_FLAG_CLIP_BEHAVIOR 0x1

namespace CoreLib {
s16 atan2(s32, s32);
}

struct BCAFile;
typedef daBombking_c::state_function PMF;

enum KingBobOmbAsset {
    ASSET_BOMBKING_DAMAGE_BCA = 0x02bb,
    ASSET_BOMBKING_GETUP_BCA = 0x02bc,
    ASSET_BOMBKING_JUMP_BCA = 0x02bd,
    ASSET_BOMBKING_JUMPED_BCA = 0x02be,
    ASSET_BOMBKING_LIFT_BCA = 0x02bf,
    ASSET_BOMBKING_START_BCA = 0x02c0,
    ASSET_BOMBKING_STRUGGLE_BCA = 0x02c1,
    ASSET_BOMBKING_THROW_BCA = 0x02c2,
    ASSET_BOMBKING_WAIT1_BCA = 0x02c3,
    ASSET_BOMBKING_WAIT2_BCA = 0x02c4,
    ASSET_BOMBKING_WALK1_BCA = 0x02c5,
    ASSET_BOMBKING_WALK2_BCA = 0x02c6,
    ASSET_BOMB_KING_BMD = 0x02c7
};

ModelFileRef g_bombking_model_file(ASSET_BOMB_KING_BMD);
AnimationFileRef g_bombking_getup_animation_file(ASSET_BOMBKING_GETUP_BCA);
AnimationFileRef g_bombking_damage_animation_file(ASSET_BOMBKING_DAMAGE_BCA);
AnimationFileRef g_bombking_jump_animation_file(ASSET_BOMBKING_JUMP_BCA);
AnimationFileRef g_bombking_jumped_animation_file(ASSET_BOMBKING_JUMPED_BCA);
AnimationFileRef g_bombking_lift_animation_file(ASSET_BOMBKING_LIFT_BCA);
AnimationFileRef g_bombking_struggle_animation_file(ASSET_BOMBKING_STRUGGLE_BCA);
AnimationFileRef g_bombking_throw_animation_file(ASSET_BOMBKING_THROW_BCA);
AnimationFileRef g_bombking_wait1_animation_file(ASSET_BOMBKING_WAIT1_BCA);
AnimationFileRef g_bombking_wait2_animation_file(ASSET_BOMBKING_WAIT2_BCA);
AnimationFileRef g_bombking_walk1_animation_file(ASSET_BOMBKING_WALK1_BCA);
AnimationFileRef g_bombking_walk2_animation_file(ASSET_BOMBKING_WALK2_BCA);
AnimationFileRef g_bombking_start_animation_file(ASSET_BOMBKING_START_BCA);

FxVec3 s_held_player_carry_offsets[2] = {
    FxVec3(0x2c000, -0x19000, 0x34000),
    FxVec3(0x44000, -0x19000, 0x34000),
};

VecFx32 s_collision_sphere_offset = { 0, 0x3c000, 0 };

PMF s_inactive_state[2] = { &daBombking_c::enter_inactive, &daBombking_c::tick_inactive };
PMF s_intro_talk_state[2] = { &daBombking_c::enter_intro_talk, &daBombking_c::tick_intro_talk };
PMF s_activate_state[2] = { &daBombking_c::enter_activate, &daBombking_c::tick_activate };
PMF s_bombking_chase_state[2] = { &daBombking_c::enter_chase, &daBombking_c::tick_chase };
PMF s_throw_bomb_state[2] = { &daBombking_c::enter_throw_bomb, &daBombking_c::tick_throw_bomb };
PMF s_held_by_player_state[2] = { &daBombking_c::enter_held_by_player, &daBombking_c::tick_held_by_player };
PMF s_thrown_state[2] = { &daBombking_c::enter_thrown, &daBombking_c::tick_thrown };
PMF s_bounce_off_hill_state[2]
        = { &daBombking_c::enter_bounce_off_hill, &daBombking_c::tick_bounce_off_hill };
PMF s_return_home_state[2] = { &daBombking_c::enter_return_home, &daBombking_c::tick_return_home };
PMF s_home_talk_state[2] = { &daBombking_c::enter_home_talk, &daBombking_c::tick_home_talk };
PMF s_damaged_state[2] = { &daBombking_c::enter_damaged, &daBombking_c::tick_damaged };
PMF s_knockback_state[2] = { &daBombking_c::enter_knockback, &daBombking_c::tick_knockback };
PMF s_get_up_state[2] = { &daBombking_c::enter_get_up, &daBombking_c::tick_get_up };
PMF s_grab_player_state[2] = { &daBombking_c::enter_grab_player, &daBombking_c::tick_grab_player };
PMF s_carry_player_state[2] = { &daBombking_c::enter_carry_player, &daBombking_c::tick_carry_player };
PMF s_throw_player_state[2] = { &daBombking_c::enter_throw_player, &daBombking_c::tick_throw_player };
PMF s_walk_home_state[2] = { &daBombking_c::enter_walk_home, &daBombking_c::tick_walk_home };
PMF s_defeated_state[2] = { &daBombking_c::enter_defeated, &daBombking_c::tick_defeated };

extern "C" {
extern unsigned char g_current_star_id;

extern dCamera_c* g_camera;

extern int g_level_min_y;
}

extern void play_bank3_sound_at_position(unsigned int a, const FxVec3* p);
extern "C" void sound_set_range0(void);

#pragma defer_codegen off

daBombking_c::~daBombking_c()
{ }

int daBombking_c::check_knockback_hit()
{
    unsigned int v = this->md_cc_ac_pos_c2.other_owner;
    if (v == 0)
        return 0;
    if (dActor_c::find_with_id(v) == 0)
        return 0;
    if ((this->md_cc_ac_pos_c2.hit_flags & DCC_EXPLOSION) == 0)
        return 0;
    king_bob_omb_set_state(s_knockback_state);
    return 1;
}

void daBombking_c::detonate_spawned_bombs()
{
    int i = 0;
    do {
        daBmb_c* bmb = (daBmb_c*)dActor_c::find_with_id(this->m_spawned_id[i]);
        if (bmb) {
            bmb->m_hurt_damage = 0;
            bmb->m_detonate = 1;
        }
        i++;
    } while (i < BK_NUM_BOMB_SLOTS);
}

int daBombking_c::tick_defeated()
{
    dCamera_c* cam = g_camera;
    FxVec3 v;
    FxVec3 t;
    FxVec3 u;

    if (this->m_talking_player->get_talk_state() != PLAYER_TALK_NONE) {
        cam->set_flag_3();
        return 1;
    }

    cam->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
    v.x = 0;
    v.y = 0;
    v.z = 0;
    g_scratch_mtx = this->m_blend_anm_model.mat4x3;
    MTX_Concat43(&this->m_blend_anm_model.data.transforms[1], &g_scratch_mtx, &g_scratch_mtx);

    v.x = g_scratch_mtx.t.x;
    v.y = g_scratch_mtx.t.y;
    v.z = g_scratch_mtx.t.z;
    vec3_lsl(&t, &v, BK_POS_SHIFT);
    v.x = t.x;
    v.y = t.y;
    v.z = t.z;
    play_bank3_sound_at_position(NCS_SE_SCT_BMK_DOWN, &this->m_cam_space_pos);

    this->untrack_and_spawn_star(this->m_star_tracked, this->mStarID, v, BK_STAR_SPAWN_HOW);
    ParticleFx::EffectSystem::new_simple(PTCL_KING_BOB_OMB_DEFEAT, v.x, v.y, v.z);
    u.x = v.x;
    u.y = v.y;
    u.z = v.z;
    this->triple_poof_dust_at(u);

    if (this->m_music_layer3 == 1) {
        this->m_music_layer3 = 0;
        Audio::stop_loaded_music_layer3();
        sound_set_range0();
        Audio::change_music_volume(SOUND_VOLUME_MAX, FX32_CONST(21.4));
    }
    this->fBase_c::mark_for_destruction();
    return 1;
}

int daBombking_c::enter_defeated()
{
    this->m_anim_speed = BK_FAST_ANIM_SPEED;
    this->m_horz_speed = 0;
    this->m_state_timer = BK_DEFEATED_FRAMES;
    detonate_spawned_bombs();
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_damage_animation_file.file_ptr, 0, ANIM_LOOP, FX32_ONE, 0
    );
    return 1;
}

int daBombking_c::tick_walk_home()
{
    short ang = vec3_horz_angle(&this->m_pos, &this->m_home_pos);
    if (check_knockback_hit() == 1)
        return 1;
    daPly_c* p = this->closest_player();
    if (p != 0) {
        VecFx32 v = p->m_pos;
        if (vec3_dist(&this->m_arena_pos, &v) < FX32_CONST(1600)) {
            if (this->m_arena_pos.y - FX32_CONST(100) < v.y) {
                king_bob_omb_set_state(s_bombking_chase_state);
                return 1;
            }
        }
    }
    if (this->m_sound_cooldown == 0) {
        play_bank3_sound_at_position(NCS_SE_SCT_BMK_WALK, &this->m_cam_space_pos);
        this->m_sound_cooldown = BK_WALK_STEP_SOUND_FRAMES;
    }
    approach_angle(&this->m_prev_angle.y, ang, BK_TURN_DIV, DEG(22.5), DEG(1.40625));
    this->m_angle.y = this->m_prev_angle.y;
    if (vec3_dist(&this->m_pos, &this->m_home_pos) < FX32_CONST(50)) {
        king_bob_omb_set_state(s_inactive_state);
    }
    return 1;
}

int daBombking_c::enter_walk_home()
{
    this->m_vert_accel = -FX32_CONST(2);
    this->m_anim_speed = BK_FAST_ANIM_SPEED;
    this->m_horz_speed = FX32_CONST(10);
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_walk1_animation_file.file_ptr, BK_BLEND_FRAMES_SHORT, ANIM_LOOP, FX32_ONE, 0
    );
    return 1;
}

int daBombking_c::tick_throw_player()
{
    if (check_knockback_hit() == 1) {
        detonate_spawned_bombs();
        if (this->m_held_actor != 0) {
            (this->m_held_actor)->be_thrown(0, FX32_CONST(80), this->m_angle.y);
            this->m_talking_player = this->m_held_actor;
            this->m_held_actor = 0;
        }
        return 1;
    }
    if ((&this->m_blend_anm_model)->will_hit_frame(BK_THROW_RELEASE_FRAME)) {
        if (this->m_held_actor != 0) {
            (this->m_held_actor)->be_thrown(FX32_CONST(40), FX32_CONST(80), this->m_angle.y);
            this->m_talking_player = this->m_held_actor;
            this->m_held_actor = 0;
            play_bank3_sound_at_position(NCS_SE_SCT_BMK_THROW, &this->m_cam_space_pos);
        }
    }
    if ((&this->m_blend_anm_model)->finished()) {
        king_bob_omb_set_state(s_walk_home_state);
    }
    return 1;
}

struct BCAFile;

int daBombking_c::enter_throw_player()
{
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_throw_animation_file.file_ptr, 0, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    this->m_horz_speed = 0;
    return 1;
}

int daBombking_c::tick_carry_player()
{
    if (check_knockback_hit() == 1) {
        detonate_spawned_bombs();
        if (this->m_held_actor != 0) {
            (this->m_held_actor)->be_thrown(0, FX32_CONST(80), this->m_angle.y);
            this->m_talking_player = this->m_held_actor;
            this->m_held_actor = 0;
        }
        return 1;
    }

    FxVec3 v;
    v.x = this->m_arena_pos.x;
    v.y = this->m_arena_pos.y;
    v.z = this->m_arena_pos.z;

    if (g_current_star_id != 1) {
        v.x = this->m_pos.x;
        v.y = this->m_pos.y;
        v.z = this->m_pos.z;
        this->m_prev_angle.y += DEG(22.5);
        this->m_horz_speed = 0;
    } else {
        s16 a = vec3_horz_angle(&this->m_pos, &v);
        approach_angle(&this->m_prev_angle.y, a, BK_TURN_DIV, DEG(22.5), DEG(1.40625));
    }

    this->m_angle.y = this->m_prev_angle.y;

    if (vec3_dist(&this->m_pos, &v) > FX32_CONST(30)) {
        if (this->m_sound_cooldown == 0) {
            play_bank3_sound_at_position(NCS_SE_SCT_BMK_WALK, &this->m_cam_space_pos);
            this->m_sound_cooldown = BK_WALK_SOUND_FRAMES;
        }
    } else {
        if (this->m_sound_cooldown == 0) {
            this->m_sound_cooldown = BK_SWING_SOUND_FRAMES;
            play_bank3_sound_at_position(NCS_SE_SCT_BMK_SWING, &this->m_cam_space_pos);
        }
    }

    if (this->m_state_timer == 0)
        king_bob_omb_set_state(&s_throw_player_state);
    return 1;
}

int daBombking_c::enter_carry_player()
{
    m_vert_accel = -FX32_CONST(2);
    m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_walk2_animation_file.file_ptr, 0, ANIM_LOOP, FX32_ONE, 0
    );
    m_state_timer = BK_CARRY_FRAMES;
    m_horz_speed = FX32_CONST(10);
    return 1;
}

int daBombking_c::tick_grab_player()
{
    if (check_knockback_hit() == 1 || (this->m_held_actor != 0 && this->m_held_actor->get_health() == 0)) {
        detonate_spawned_bombs();
        if (this->m_held_actor != 0) {
            (this->m_held_actor)->be_thrown(0, FX32_CONST(80), this->m_angle.y);
            this->m_talking_player = this->m_held_actor;
            this->m_held_actor = 0;
        }
        return 1;
    }
    if ((&this->m_blend_anm_model)->finished()) {
        king_bob_omb_set_state(s_carry_player_state);
    }
    return 1;
}

int daBombking_c::enter_grab_player()
{
    this->m_vert_accel = -FX32_CONST(2);
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_lift_animation_file.file_ptr, 0, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    return 1;
}

int daBombking_c::tick_get_up()
{
    s16 ang = this->horz_angle_to_c_player();
    approach_angle(&this->m_prev_angle.y, ang, 1, DEG(7.03125), DEG(7.03125));
    this->m_angle.y = this->m_prev_angle.y;
    if ((&this->m_blend_anm_model)->finished()) {
        king_bob_omb_set_state(s_bombking_chase_state);
    }
    return 1;
}

int daBombking_c::enter_get_up()
{
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_getup_animation_file.file_ptr, 0, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    return 1;
}

static inline int is_flag_set(dActor_c* actor, u32 bit)
{
    return (actor->m_flags & bit) != 0;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

int daBombking_c::tick_knockback()
{
    short msg;

    if (m_with_mesh_clsn.is_on_ground() != 0) {
        if (m_health <= 0) {
            if (m_horz_speed != 0) {
                m_horz_speed = 0;
                shake_screen(FX32_CONST(2000));
            }
            if ((unsigned short)(m_talking_player->m_state_flags & PLAYER_SF_HELD_BY_MESSAGE) != 0)
                return 1;

            approach_angle(&m_prev_angle.y, horz_angle_to_c_player(), BK_TURN_DIV, DEG(22.5), DEG(2.8125));
            m_angle.y = m_prev_angle.y;
            if (angle_delta(horz_angle_to_c_player(), m_angle.y) < DEG(22.5)) {
                daPly_c* pl = m_talking_player;
                if (pl->start_talk(*this, 1) != 0) {
                    msg = 0;
                    if (g_current_star_id == 1) {
                        msg += (short)(pl->create_param + BK_MSG_HIT_BASE);
                    } else {
                        msg = BK_MSG_HIT;
                    }
                    Audio::change_music_volume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
                    if (pl->show_message(*this, msg, &m_pos, 0, 0) != 0) {
                        play_bank3_sound_at_position(NCS_SE_SCT_BMK_MESSAGE, &m_cam_space_pos);
                        king_bob_omb_set_state(&s_defeated_state);
                    }
                }
            }
            return 1;
        }

        if (m_action_step == KNOCKBACK_STEP_FALL) {
            play_bank3_sound_at_position(NCS_SE_SCT_BMK_FALL, &m_cam_space_pos);
            shake_screen(FX32_CONST(2000));
            huge_landing_dust(1);
            m_action_step = KNOCKBACK_STEP_LANDED;
        }
        if (m_state_timer == 0) {
            m_spawn_slot = 0;
            king_bob_omb_set_state(&s_get_up_state);
            return 1;
        }
        if (vec3_dist(&m_arena_pos, &m_pos) < FX32_CONST(600)) {
            short delta = (((unsigned)random_int_internal(&g_actor_rng.value) >> 8) & 0xf) << 12;
            if (delta < -DEG(90))
                delta = -DEG(90);
            else if (delta > DEG(90))
                delta = DEG(90);
            m_target_ang_y += delta;
        } else {
            m_target_ang_y = vec3_horz_angle(&m_pos, &m_arena_pos);
        }
        m_action_step = KNOCKBACK_STEP_FALL;
        m_speed.y = FX32_CONST(30);
        m_horz_speed = FX32_CONST(10);
    } else {
        if (m_speed.y < 0) {
            unsigned int id = md_cc_ac_pos_c.other_owner;
            if (id != 0) {
                daPly_c* a = static_cast<daPly_c*>(dActor_c::find_with_id(id));
                if (a != 0) {
                    if (is_player_actor(a)) {
                        VecFx32 v = a->m_pos;
                        if (m_pos.y > v.y)
                            a->crush_from_above(1);
                    }
                }
            }
        }
    }

    m_angle.y = m_prev_angle.y;
    approach_angle(&m_prev_angle.y, m_target_ang_y, BK_TURN_DIV, DEG(22.5), DEG(2.8125));
    return 1;
}

int daBombking_c::enter_knockback()
{
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_damage_animation_file.file_ptr, 0, ANIM_LOOP, FX32_ONE, 0
    );
    this->m_state_timer = BK_KNOCKBACK_FRAMES;
    this->m_target_ang_y = vec3_horz_angle(&this->m_pos, &this->m_arena_pos);
    this->m_health -= 1;
    this->m_action_step = KNOCKBACK_STEP_FALL;
    this->m_speed.y = FX32_CONST(40);
    this->m_horz_speed = FX32_CONST(5);
    if (this->m_health <= 0)
        this->m_flags = BK_FLAGS_BASE;
    this->m_vert_accel = -FX32_CONST(2);
    return 1;
}

int daBombking_c::tick_damaged()
{
    s16 ang = this->horz_angle_to_c_player();
    approach_angle(&this->m_prev_angle.y, ang, 1, DEG(7.03125), DEG(7.03125));
    this->m_angle.y = this->m_prev_angle.y;
    if (this->m_state_timer == 0)
        king_bob_omb_set_state(&s_get_up_state);
    return 1;
}

int daBombking_c::enter_damaged()
{
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_damage_animation_file.file_ptr, 0, ANIM_LOOP, FX32_ONE, 0
    );
    this->m_state_timer = BK_DAMAGED_FRAMES;
    return 1;
}

int daBombking_c::tick_home_talk()
{
    FxVec3 a;
    FxVec3 look;
    FxVec3 pos;
    FxVec3 input;
    FxVec3 output;
    FxVec3 ppos;
    FxVec3 scaled;
    FxVec3 dust_pos;
    dCamera_c* cam;
    daPly_c* player;
    int* pp;
    s16 ang;

    cam = g_camera;
    if ((&this->m_blend_anm_model)->will_hit_frame(BK_STOMP_FRAME)) {
        shake_screen(FX32_CONST(2000));
        play_bank3_sound_at_position(NCS_SE_SCT_BMK_STOMP, &this->m_cam_space_pos);
        a.x = 0;
        a.y = 0;
        a.z = 0;
        g_scratch_mtx = this->m_blend_anm_model.mat4x3;
        MTX_Concat43(&this->m_blend_anm_model.data.transforms[BK_BONE_STOMP], &g_scratch_mtx, &g_scratch_mtx);
        a.x = g_scratch_mtx.t.x;
        a.y = g_scratch_mtx.t.y;
        a.z = g_scratch_mtx.t.z;
        vec3_lsl(&scaled, &a, BK_POS_SHIFT);
        a.x = scaled.x;
        dust_pos.x = scaled.x;
        a.y = scaled.y;
        dust_pos.y = scaled.y;
        a.z = scaled.z;
        dust_pos.z = scaled.z;
        this->huge_landing_dust_at(dust_pos, 1);
    }
    player = this->m_talking_player;
    if (player->get_talk_state() != PLAYER_TALK_NONE) {
        pp = &player->m_pos.x;
        input.x = 0;
        input.y = 0;
        input.z = 0;
        output.x = 0;
        output.y = 0;
        output.z = 0;
        ppos.x = pp[0];
        ppos.y = pp[1];
        ppos.z = pp[2];
        ang = vec3_horz_angle(&this->m_pos, &ppos);
        look.x = this->m_pos.x;
        look.y = this->m_pos.y;
        look.z = this->m_pos.z;
        pos.x = this->m_pos.x;
        pos.y = this->m_pos.y;
        pos.z = this->m_pos.z;
        look.y += FX32_CONST(256);
        input.z = FX32_CONST(2048);
        matrix4_x3_from_rotation_y(&g_scratch_mtx, ang);
        MTX_MultVec43(&input, &g_scratch_mtx, &output);
        pos.y += FX32_CONST(256);
        pos.x += output.x;
        pos.z += output.z;
        cam->set_look_at(look);
        cam->set_pos(pos);
        approach_linear(this->m_angle.y, ang, DEG(11.25));
        this->m_prev_angle.y = this->m_angle.y;
        return 1;
    }
    cam->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
    if ((&this->m_blend_anm_model)->finished()) {
        king_bob_omb_set_state(&s_bombking_chase_state);
    }
    return 1;
}

int daBombking_c::enter_home_talk()
{
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_start_animation_file.file_ptr, BK_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    return 1;
}

int daBombking_c::tick_return_home()
{
    short horz;
    short vert;
    FxVec3 v_a;
    FxVec3 v_b;
    FxVec3 vC;

    if (this->m_action_step != RETURN_STEP_LANDED) {
        horz = vec3_horz_angle(&this->m_pos, &this->m_arena_pos);
        vert = vec3_vert_angle(&this->m_pos, &this->m_arena_pos);
        vec3_dist(&this->m_pos, &this->m_arena_pos);
        v_a.x = 0;
        v_a.y = 0;
        v_a.z = 0;
        approach_angle(&this->m_prev_angle.x, vert, BK_TURN_DIV, DEG(22.5), DEG(4.21875));
        approach_angle(&this->m_prev_angle.y, horz, BK_TURN_DIV, DEG(22.5), DEG(4.21875));
        this->m_angle.y = this->m_prev_angle.y;
        if ((&this->m_blend_anm_model)->finished() == 0)
            return 1;
        v_b.x = 0;
        v_b.y = FX32_CONST(60);
        v_b.z = FX32_CONST(40);
        vC.x = 0;
        vC.y = 0;
        vC.z = 0;
        matrix4_x3_from_rotation_y(&g_scratch_mtx, this->m_prev_angle.y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, this->m_prev_angle.x);
        MTX_MultVec43(&v_b, &g_scratch_mtx, &vC);
        this->m_speed.x = vC.x;
        if (this->m_action_step == RETURN_STEP_LAUNCH) {
            this->m_speed.y = vC.y;
            if (this->m_speed.y > FX32_CONST(60))
                this->m_speed.y = FX32_CONST(60);
            else if (this->m_speed.y < FX32_CONST(30))
                this->m_speed.y = FX32_CONST(30);
        }
        this->m_speed.z = vC.z;
        this->m_speed.y += this->m_vert_accel;
        v_a.x = this->m_pos.x;
        v_a.y = this->m_pos.y;
        v_a.z = this->m_pos.z;
        v_a.y = this->m_arena_pos.y;
        if (vec3_dist(&v_a, &this->m_arena_pos) > FX32_CONST(1600))
            return 1;
        this->m_action_step = RETURN_STEP_FLY;
    }

    if (this->m_with_mesh_clsn.is_on_ground() != 0) {
        daPly_c* pl = this->closest_player();
        if (pl != 0) {
            VecFx32 D = pl->m_pos;
            if (vec3_dist(&this->m_arena_pos, &D) > FX32_CONST(1600)
                || this->m_arena_pos.y - FX32_CONST(100) > D.y) {
                this->m_speed.x = 0;
                this->m_speed.y = 0;
                this->m_speed.z = 0;
                king_bob_omb_set_state(&s_walk_home_state);
                return 1;
            }
        }

        if (this->m_action_step == RETURN_STEP_FLY) {
            this->m_blend_anm_model.set_anim(
                    *(BCAFile*)g_bombking_jumped_animation_file.file_ptr, 0, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
            this->m_vert_accel = -FX32_CONST(2);
            this->m_flags = BK_FLAGS_BASE | BK_FLAG_CLIP_RENDER;
            play_bank3_sound_at_position(NCS_SE_SCT_BMK_STOMP, &this->m_cam_space_pos);
            shake_screen(FX32_CONST(4000));
            spawn_boss_landing_dust_here(1);
            this->m_action_step = RETURN_STEP_LANDED;
            this->m_speed.x = 0;
            this->m_speed.y = 0;
            this->m_speed.z = 0;
            return 1;
        }

        if ((&this->m_blend_anm_model)->finished() != 0) {
            daPly_c* pl2 = this->m_talking_player;
            FxVec3 E = this->m_pos;
            unsigned short m;
            E.y += FX32_CONST(200);
            m = pl2->m_state_flags & PLAYER_SF_HELD_BY_MESSAGE;
            if (m == 0) {
                if (pl2->show_message(*this, BK_MSG_RETURN_HOME, &E, 0, 0) != 0) {
                    g_camera->set_flag_3();
                    play_bank3_sound_at_position(NCS_SE_SCT_BMK_MESSAGE, &this->m_cam_space_pos);
                    king_bob_omb_set_state(&s_home_talk_state);
                }
            }
        }
    }

    return 1;
}

int daBombking_c::enter_return_home()
{
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_jump_animation_file.file_ptr, 0, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    play_bank3_sound_at_position(NCS_SE_SCT_BMK_JUMP, &this->m_cam_space_pos);
    this->m_with_mesh_clsn.clear_ground_flag();
    this->m_prev_angle.x = 0;
    this->m_horz_speed = 0;
    this->m_speed.x = 0;
    this->m_speed.y = 0;
    this->m_speed.z = 0;
    this->m_action_step = RETURN_STEP_LAUNCH;
    this->m_vert_accel = -FX32_CONST(6);
    return 1;
}

int daBombking_c::tick_bounce_off_hill()
{
    if (this->m_state_timer != 0)
        return 1;
    if (*&g_level_min_y > this->m_pos.y) {
        king_bob_omb_set_state(s_return_home_state);
        return 1;
    }
    if (this->m_with_mesh_clsn.is_on_ground() != 0) {
        if (this->m_action_step == BOUNCE_STEP_FALL) {
            shake_screen(FX32_CONST(2000));
            spawn_boss_landing_dust_here(1);
            play_bank3_sound_at_position(NCS_SE_SCT_BMK_FALL, &this->m_cam_space_pos);
            this->m_state_timer = BK_BOUNCE_FRAMES;
            this->m_speed.y = FX32_CONST(20);
            this->m_horz_speed = FX32_CONST(10);
            this->m_action_step = BOUNCE_STEP_BOUNCED;
        } else {
            king_bob_omb_set_state(s_return_home_state);
        }
    }
    return 1;
}

int daBombking_c::enter_bounce_off_hill()
{
    this->m_vert_accel = -FX32_CONST(2);
    this->m_speed.y = FX32_CONST(30);
    this->m_horz_speed = FX32_CONST(20);
    this->m_action_step = BOUNCE_STEP_FALL;
    this->m_state_timer = BK_BOUNCE_FRAMES;
    this->m_flags = BK_FLAGS_BASE;
    shake_screen(FX32_CONST(4000));
    spawn_boss_landing_dust_here(1);
    return 1;
}

int daBombking_c::tick_thrown()
{
    if (this->m_with_mesh_clsn.is_on_ground() != 0) {
        this->m_horz_speed = 0;
        if ((this->m_arena_pos.y - FX32_CONST(40)) > this->m_pos.y) {
            play_bank3_sound_at_position(NCS_SE_SCT_BMK_FALL, &this->m_cam_space_pos);
            king_bob_omb_set_state(&s_bounce_off_hill_state);
        } else {
            if (this->m_action_step == THROWN_STEP_FLY) {
                play_bank3_sound_at_position(NCS_SE_SCT_BMK_FALL, &this->m_cam_space_pos);
                play_bank3_sound_at_position(NCS_SE_SCT_BMK_DAMAGE, &this->m_cam_space_pos);
                shake_screen(FX32_CONST(2000));
                spawn_boss_landing_dust_here(1);
                this->m_action_step = THROWN_STEP_LANDED;
                this->m_health -= 1;
            }
            if (this->m_health > 0) {
                king_bob_omb_set_state(&s_damaged_state);
            } else {
                daPly_c* other = this->m_talking_player;
                if (other != 0 && (unsigned short)(other->m_state_flags & PLAYER_SF_HELD_BY_MESSAGE) == 0
                    && other->start_talk(*this, 1) != 0) {
                    short msg = 0;
                    Audio::change_music_volume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
                    if (g_current_star_id == 1) {
                        msg += (short)(other->create_param + BK_MSG_HIT_BASE);
                    } else {
                        msg = BK_MSG_HIT;
                    }

                    if (other->show_message(*this, msg, &this->m_pos, 0, 0) != 0) {
                        play_bank3_sound_at_position(NCS_SE_SCT_BMK_MESSAGE, &this->m_cam_space_pos);
                        king_bob_omb_set_state(&s_defeated_state);
                    }
                }
            }
        }
    }
    return 1;
}

int daBombking_c::enter_thrown()
{
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_damage_animation_file.file_ptr, 0, ANIM_LOOP, FX32_ONE, 0
    );
    if (this->m_health <= 0)
        this->m_flags = BK_FLAGS_BASE;
    this->m_with_mesh_clsn.clear_ground_flag();
    this->m_action_step = THROWN_STEP_FLY;
    this->m_vert_accel = -FX32_CONST(2);
    this->m_speed.y = FX32_CONST(40);
    this->m_horz_speed = FX32_CONST(20);
    this->m_terminal_velocity = -FX32_CONST(60);
    return 1;
}

int daBombking_c::tick_held_by_player()
{
    if (this->m_action_step == HELD_STEP_HELD && is_flag_set(this, ACTOR_FLAG_CARRIED)) {
        this->m_blend_anm_model.set_anim(
                *(BCAFile*)g_bombking_struggle_animation_file.file_ptr, 0, ANIM_LOOP, FX32_ONE, 0
        );
        this->m_action_step = HELD_STEP_STRUGGLE;
    }

    daPly_c* obj = this->m_held_actor;
    if (obj == 0) {
        king_bob_omb_set_state(&s_thrown_state);
        return 1;
    }
    VecFx32 copy = obj->m_pos;
    if (vec3_dist(&this->m_arena_pos, &copy) > FX32_CONST(1600)
        || this->m_arena_pos.y - FX32_CONST(10) > copy.y) {
        this->m_held_actor->drop_actor();
        this->m_held_actor = 0;
        king_bob_omb_set_state(&s_thrown_state);
        return 1;
    }

    if (is_flag_set(this, ACTOR_FLAG_THROWN) || is_flag_set(this, ACTOR_FLAG_DROPPED)
        || !is_flag_set(this, ACTOR_FLAG_HELD)) {
        if (is_flag_set(this, ACTOR_FLAG_THROWN))
            this->m_prev_angle.y = this->m_held_actor->m_angle.y;
        this->m_angle.y = this->m_prev_angle.y;
        this->md_cc_ac_pos_c.flags &= ~DCC_CHAR_MOVEMENT;
        king_bob_omb_set_state(&s_thrown_state);
        daPly_c* p = this->m_held_actor;
        if (p != 0 && p->create_param == PLAYER_CHAR_WARIO) {
            this->m_speed.y = FX32_CONST(50);
            this->m_horz_speed = FX32_CONST(30);
        }
        this->m_held_actor = 0;
    }
    return 1;
}

int daBombking_c::enter_held_by_player()
{
    this->md_cc_ac_pos_c.flags |= DCC_CHAR_MOVEMENT;
    this->m_vert_accel = 0;
    this->m_horz_speed = 0;
    this->m_action_step = HELD_STEP_HELD;
    return 1;
}

int daBombking_c::tick_throw_bomb()
{
    struct FxVec3 input, output, v[2];
    daBmb_c* target;
    daPly_c* player;

    if (check_knockback_hit() == 1) {
        detonate_spawned_bombs();
        return 1;
    }

    if (this->m_spawned_thrown[this->m_spawn_slot] == 0) {
        target = (daBmb_c*)dActor_c::find_with_id(this->m_spawned_id[this->m_spawn_slot]);
        if (target != 0) {
            target->m_pos.x = this->m_throw_pos.x;
            target->m_pos.y = this->m_throw_pos.y;
            target->m_pos.z = this->m_throw_pos.z;
            target->m_prev_angle.x = this->m_prev_angle.x;
            target->m_prev_angle.y = this->m_prev_angle.y;
            target->m_prev_angle.z = this->m_prev_angle.z;
            target->m_angle.x = this->m_angle.x;
            target->m_angle.y = this->m_angle.y;
            target->m_angle.z = this->m_angle.z;
            target->light_fuse(BK_BOMB_FUSE_FRAMES);
            if ((&this->m_blend_anm_model)->will_hit_frame(BK_BOMB_RELEASE_FRAME) != 0
                || check_knockback_hit() == 1) {
                input.x = 0;
                input.y = 0;
                input.z = FX32_CONST(40);
                output.x = 0;
                output.y = 0;
                output.z = 0;
                v[0].x = 0;
                v[0].y = 0;
                v[0].z = 0;
                player = this->closest_player();
                if (player != 0) {
                    int* q = &player->m_pos.x;
                    v[1].x = q[0];
                    v[1].y = q[1];
                    v[1].z = q[2];
                    v[0].x = v[1].x - this->m_throw_pos.x;
                    v[0].y = v[1].y - this->m_throw_pos.y;
                    v[0].z = v[1].z - this->m_throw_pos.z;
                    matrix4_x3_from_rotation_y(&g_scratch_mtx, CoreLib::atan2(v[0].x, v[0].z));
                    matrix4_x3_apply_in_place_to_rotation_x(
                            &g_scratch_mtx, (-CoreLib::atan2(v[0].y, vec3_horz_len(&v[0])))
                    );
                    output.y += FX32_CONST(20);
                    target->chase_closest_player();
                    target->m_speed.x = output.x;
                    target->m_speed.y = output.y;
                    target->m_speed.z = output.z;
                    target->m_horz_speed = FX32_CONST(20);
                    target->m_vert_accel = -FX32_CONST(2);
                    MTX_MultVec43(&input, &g_scratch_mtx, &output);
                }
                this->m_spawned_thrown[this->m_spawn_slot] = 1;
                target->m_carry_matrix = 0;
            }
        }
    } else {
        if (check_knockback_hit() == 1) {
            return 1;
        }
    }

    if ((&this->m_blend_anm_model)->finished() != 0) {
        player = this->closest_player();
        if (player != 0) {
            if (player->create_param != PLAYER_CHAR_YOSHI) {
                this->m_throw_cooldown = BK_THROW_COOLDOWN_FRAMES;
            }
        }
        king_bob_omb_set_state(&s_bombking_chase_state);
    }
    return 1;
}

int daBombking_c::enter_throw_bomb()
{
    int i;
    int r;

    this->m_anim_speed = 1;
    this->m_vert_accel = -FX32_CONST(2);
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_throw_animation_file.file_ptr, 0, ANIM_PLAY_ONCE, FX32_ONE, 0
    );

    this->m_horz_speed = 0;

    for (i = 0; i < this->m_phase; i++) {
        if (this->m_spawned_id[i] == 0) {
            r = (int
            )dActor_c::spawn(ACTOR_BOMBHEI, BK_BOMBHEI_PARAM, this->m_throw_pos, 0, this->m_area_id, -1);
            if (r != 0) {
                this->m_spawned_id[i] = ((dActor_c*)r)->unique_id;
                this->m_spawn_slot = i;
                return 1;
            }
        }
    }

    this->m_action_step = 0;
    return 1;
}

int daBombking_c::tick_chase()
{
    daPly_c* p;
    dActor_c* a;
    int is_type;
    int index;
    int empty;
    int z;
    unsigned int id;
    int v4a0;
    int slot;

    if (this->m_sound_cooldown == 0) {
        play_bank3_sound_at_position(NCS_SE_SCT_BMK_WALK, &this->m_cam_space_pos);
        this->m_sound_cooldown = BK_WALK_SOUND_FRAMES;
    }
    if (check_knockback_hit() == 1) {
        detonate_spawned_bombs();
        return 1;
    }

    p = this->closest_player();
    if (p != 0) {
        VecFx32 v = p->m_pos;
        if (vec3_dist(&this->m_arena_pos, &v) > FX32_CONST(1600)
            || (this->m_arena_pos.y - FX32_CONST(10)) > v.y) {
            this->m_horz_speed = 0;
            king_bob_omb_set_state(s_walk_home_state);
            return 1;
        }

        approach_angle(
                &this->m_prev_angle.y,
                this->horz_angle_to_c_player(),
                BK_BOMB_TURN_DIV,
                DEG(2.8125),
                DEG(1.40625)
        );
        {
            s16 ang = this->m_prev_angle.y;
            this->m_angle.y = ang;
            this->m_flags &= ~ACTOR_FLAG_GRABBABLE;
        }

        id = this->md_cc_ac_pos_c2.other_owner;
        if (id != 0) {
            a = dActor_c::find_with_id(id);
            if (a != 0) {
                is_type = (a->actor_id_value == ACTOR_PLAYER);
                if (is_type != 0) {
                    daPly_c* player = static_cast<daPly_c*>(a);
                    if (angle_delta(this->horz_angle_to_c_player(), this->m_angle.y) > DEG(56.25)) {
                        if ((this->md_cc_ac_pos_c2.hit_flags & DCC_GRAB) != 0) {
                            this->m_flags |= ACTOR_FLAG_GRABBABLE;
                            if (player->try_grab(*this) != 0) {
                                this->m_held_actor = player;
                                this->m_horz_speed = 0;
                                king_bob_omb_set_state(s_held_by_player_state);
                            }
                        }
                    } else if ((player)->grabbed_by(this) != 0) {
                        this->m_held_actor = player;
                        this->m_horz_speed = 0;
                        king_bob_omb_set_state(s_grab_player_state);
                    }
                }
            }
            return 1;
        }

        if (this->m_throw_cooldown == 0) {
            if (g_current_star_id == 1) {
                if (this->dist_to_c_player() < FX32_CONST(1000)) {
                    if (angle_delta(this->horz_angle_to_c_player(), this->m_angle.y) < DEG(56.25)) {
                        index = 0;
                        empty = index;
                        z = index;
                        for (; index < BK_NUM_BOMB_SLOTS; index++) {
                            slot = this->m_spawned_id[index];
                            if (slot != 0) {
                                if (dActor_c::find_with_id(slot) == 0) {
                                    this->m_spawned_id[index] = z;
                                    this->m_spawned_thrown[index] = z;
                                }
                            }
                            if (this->m_spawned_id[index] == 0) {
                                empty++;
                                if (empty == BK_NUM_BOMB_SLOTS)
                                    this->m_phase ^= 3;
                            }
                        }
                        v4a0 = this->m_phase;
                        if ((v4a0 == 2 && this->m_spawned_id[1] == 0)
                            || (v4a0 == 1 && empty == BK_NUM_BOMB_SLOTS)) {
                            king_bob_omb_set_state(s_throw_bomb_state);
                            return 1;
                        }
                    }
                }
            }
        }
    }
    return 1;
}

int daBombking_c::enter_chase()
{
    this->m_anim_speed = 1;
    this->m_horz_speed = FX32_CONST(5);
    this->m_vert_accel = -FX32_CONST(2);
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_walk1_animation_file.file_ptr, BK_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
    );
    return 1;
}

int daBombking_c::tick_activate()
{
    FxVec3 s;
    FxVec3 delta;
    FxVec3 v;
    if (check_knockback_hit() == 1)
        return 1;
    approach_angle(&this->m_prev_angle.y, this->horz_angle_to_c_player(), 1, DEG(7.03125), DEG(7.03125));
    this->m_angle.y = this->m_prev_angle.y;
    if ((&this->m_blend_anm_model)->will_hit_frame(BK_STOMP_FRAME)) {
        shake_screen(FX32_CONST(2000));
        play_bank3_sound_at_position(NCS_SE_SCT_BMK_STOMP, &this->m_cam_space_pos);
        s.x = 0;
        s.y = 0;
        s.z = 0;
        g_scratch_mtx = this->m_blend_anm_model.mat4x3;
        MTX_Concat43(&this->m_blend_anm_model.data.transforms[BK_BONE_STOMP], &g_scratch_mtx, &g_scratch_mtx);
        s.x = g_scratch_mtx.t.x;
        s.y = g_scratch_mtx.t.y;
        s.z = g_scratch_mtx.t.z;
        vec3_lsl(&delta, &s, BK_POS_SHIFT);
        s.x = delta.x;
        v.x = delta.x;
        s.y = delta.y;
        v.y = delta.y;
        s.z = delta.z;
        v.z = delta.z;
        this->huge_landing_dust_at(v, 1);
    }
    if ((&this->m_blend_anm_model)->finished()) {
        king_bob_omb_set_state(&s_bombking_chase_state);
    }
    return 1;
}

int daBombking_c::enter_activate()
{
    this->m_vert_accel = -FX32_CONST(2);
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_start_animation_file.file_ptr, BK_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    if (this->m_music_layer3 == 0) {
        this->m_music_layer3 = 1;
        this->m_flags = BK_FLAGS_BASE | BK_FLAG_CLIP_RENDER;
    }
    return 1;
}

int daBombking_c::tick_intro_talk()
{
    daPly_c* target = this->m_talking_player;
    int* src = &target->m_pos.x;
    FxVec3 v;
    int t = src[0];
    v.x = t;
    v.y = src[1];
    v.z = src[2];
    short ang = vec3_horz_angle(&this->m_pos, &v);
    approach_linear(this->m_angle.y, ang, DEG(11.25));
    this->m_prev_angle.y = this->m_angle.y;
    if (target->get_talk_state() == PLAYER_TALK_NONE) {
        DialogMessage::end_talk();
        sound_set_range2();
        Audio::load_and_set_music_layer3(NCS_BGM_BOSS);
        king_bob_omb_set_state(&s_activate_state);
    }
    return 1;
}

int daBombking_c::enter_intro_talk()
{
    return 1;
}

int daBombking_c::tick_inactive()
{
    int dist;
    daPly_c* player;
    unsigned int b;

    if (this->m_music_layer3 == 1) {
        this->m_music_layer3_timer++;
        if (this->m_music_layer3_timer > BK_INACTIVE_MUSIC_FRAMES) {
            this->m_flags = BK_FLAGS_BASE | BK_FLAG_CLIP_RENDER | BK_FLAG_CLIP_BEHAVIOR;
            this->m_music_layer3 = 0;
            this->m_music_layer3_timer = 0;
            this->m_health = BK_MAX_HEALTH;
            Audio::stop_loaded_music_layer3();
            sound_set_range0();
            this->m_intro_talked = 0;
        }
    }

    approach_linear(this->m_angle.y, this->m_init_angle_y, DEG(11.25));
    this->m_prev_angle.y = this->m_angle.y;

    if (check_knockback_hit() == 1) {
        return 1;
    }

    player = this->closest_player();
    if (player != 0) {
        VecFx32 ppos = player->m_pos;

        if (this->m_intro_talked == 0) {
            dist = vec3_dist(&this->m_pos, &ppos);
            if (dist < FX32_CONST(300)) {
                this->m_talking_player = player;
                FxVec3 v = this->m_pos;
                v.y = v.y + FX32_CONST(200);

                if (this->m_talking_player->start_talk(*this, 1)) {
                    DialogMessage::prepare_talk();
                    b = (g_current_star_id != 1) ? BK_MSG_INTRO
                                                 : (short)(player->create_param + BK_MSG_INTRO_BASE);
                    if (player->show_message(*this, b, &v, 0, 0)) {
                        play_bank3_sound_at_position(NCS_SE_SCT_BMK_MESSAGE, &this->m_cam_space_pos);
                        this->m_intro_talked = 1;
                        king_bob_omb_set_state(&s_intro_talk_state);
                    }
                }
            }
        } else {
            dist = vec3_dist(&this->m_pos, &ppos);
            if (dist < FX32_CONST(600)) {
                if (this->m_arena_pos.y - FX32_CONST(10) < ppos.y) {
                    king_bob_omb_set_state(&s_activate_state);
                }
            }
        }
    }

    return 1;
}

int daBombking_c::enter_inactive()
{
    this->m_horz_speed = 0;
    this->m_anim_speed = 1;
    this->m_vert_accel = -FX32_CONST(2);
    this->m_music_layer3_timer = 0;
    this->m_blend_anm_model.set_anim(
            *(BCAFile*)g_bombking_wait2_animation_file.file_ptr, BK_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0
    );
    return 1;
}

void daBombking_c::shake_screen(int strength)
{
    g_camera->shake_from_point(&m_pos, strength);
}

int daBombking_c::king_bob_omb_set_state(void* pv)
{
    m_state = (PMF*)pv;
    PMF* q = m_state;
    if (*q == 0)
        return 1;
    return (this->**q)();
}

void daBombking_c::update_shadow()
{
    int h = m_pos.y;
    if (this->m_with_mesh_clsn.is_on_ground() == 0) {
        dBgCh_Gnd rg;
        rg.set_obj_and_pos(this->m_pos, 0);
        if (rg.detect_clsn() != 0)
            h = rg.clsn_y;
    }
    int b = (this->m_flags & ACTOR_FLAG_CARRIED) != 0;
    if (b) {
        daPly_c* p = this->m_held_actor;
        if (p != 0)
            h = p->m_pos.y;
    }
    int ip = this->m_pos.y - h;
    if (ip <= FX32_ONE)
        ip = FX32_ONE;
    int scale = FX32_CONST(350) - FX_MUL(ip, BK_SHADOW_SHRINK);
    if (scale < FX32_CONST(10.0))
        scale = FX32_CONST(10.0);
    this->m_shadow_mtx = g_identity_matrix4x3;
    this->m_shadow_mtx.t.x = this->m_pos.x >> 3;
    this->m_shadow_mtx.t.y = this->m_pos.y >> 3;
    this->m_shadow_mtx.t.z = this->m_pos.z >> 3;
    drop_shadow_rad_height(
            this->m_shadow_model, this->m_shadow_mtx, scale, ip + FX32_CONST(40), BK_SHADOW_ALPHA
    );
}

void daBombking_c::update_hand_matrix()
{
    struct FxVec3 lv;
    int i;

    matrix4_x3_from_rotation_y(&this->m_blend_anm_model.mat4x3, this->m_angle.y);
    this->m_blend_anm_model.mat4x3.t.x = this->m_pos.x >> 3;
    this->m_blend_anm_model.mat4x3.t.y = this->m_pos.y >> 3;
    this->m_blend_anm_model.mat4x3.t.z = this->m_pos.z >> 3;
    MTX_Concat43(
            &this->m_blend_anm_model.data.transforms[BK_BONE_HAND],
            &this->m_blend_anm_model.mat4x3,
            &this->m_hold_mtx
    );

    this->m_carry_matrix = &this->m_hold_mtx;
    this->m_throw_pos.x = 0;
    this->m_throw_pos.y = 0;
    this->m_throw_pos.z = 0;
    this->m_throw_pos.x = this->m_hold_mtx.t.x;
    this->m_throw_pos.y = this->m_hold_mtx.t.y;
    this->m_throw_pos.z = this->m_hold_mtx.t.z;
    vec3_lsl(&lv, &this->m_throw_pos, BK_POS_SHIFT);
    this->m_throw_pos.x = lv.x;
    this->m_throw_pos.y = lv.y;
    this->m_throw_pos.z = lv.z;

    for (i = 0; i < BK_NUM_BOMB_SLOTS; i++) {
        unsigned int id;
        void* actor;

        if (this->m_spawned_thrown[i] != 0)
            continue;
        id = this->m_spawned_id[i];
        if (id == 0)
            continue;
        actor = dActor_c::find_with_id(id);
        if (actor == 0)
            continue;

        g_scratch_mtx = this->m_hold_mtx;
        matrix4_x3_apply_in_place_to_translation(
                &g_scratch_mtx, FX32_CONST(11), -FX32_CONST(7), -FX32_CONST(6)
        );
        matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, DEG(90), -DEG(22.5), FX32_CONST(2));
        this->m_hold_mtx = g_scratch_mtx;
        ((dActor_c*)actor)->m_carry_matrix = &this->m_hold_mtx;
    }
}

void daBombking_c::attach_held_player()
{
    daPly_c* player = m_held_actor;
    int idx = 0;
    if (player == 0)
        return;
    if (player->create_param == PLAYER_CHAR_WARIO)
        idx = 1;
    Mat4x3* res = this->update_carry(*player, s_held_player_carry_offsets[idx]);
    this->m_blend_anm_model.mat4x3 = *res;
}

int daBombking_c::cleanup_resources()
{
    g_bombking_model_file.release();
    g_bombking_getup_animation_file.release();
    g_bombking_damage_animation_file.release();
    g_bombking_jump_animation_file.release();
    g_bombking_jumped_animation_file.release();
    g_bombking_lift_animation_file.release();
    g_bombking_struggle_animation_file.release();
    g_bombking_throw_animation_file.release();
    g_bombking_wait1_animation_file.release();
    g_bombking_wait2_animation_file.release();
    g_bombking_walk1_animation_file.release();
    g_bombking_walk2_animation_file.release();
    g_bombking_start_animation_file.release();
    return 1;
}

void daBombking_c::on_pending_destroy()
{ }

int daBombking_c::render()
{
    void* held = m_held_actor;
    if (held != 0) {
        if (is_flag_set(this, ACTOR_FLAG_CARRIED)) {
            if (((dActor_c*)held)->m_carry_matrix != 0) {
                attach_held_player();
            }
        }
    }
    m_blend_anm_model.dExtSimpleModel_c::render(0);
    return 1;
}

int daBombking_c::behavior()
{
    if (dist_to_c_player() < FX32_CONST(6000)) {
        g_camera->m_framed_actor = this;
    }

    if (m_state[1] != 0) {
        PMF* p = m_state + 1;
        (this->**p)();
    }

    m_blend_anm_model.speed = m_anim_speed << 0xc;
    m_blend_anm_model.update_verts();
    m_blend_anm_model.advance();

    if (m_state == s_held_by_player_state) {
        daPly_c* held = m_held_actor;
        if (held == 0 || !is_flag_set(this, ACTOR_FLAG_CARRIED) || held->m_carry_matrix == 0)
            update_hand_matrix();
        update_shadow();
        return 1;
    }

    dec_if_above0_short(&m_state_timer);
    dec_if_above0_byte(&m_sound_cooldown);
    dec_if_above0_byte(&m_throw_cooldown);

    if (m_state != s_return_home_state) {
        update_pos(&md_cc_ac_pos_c);
    } else {
        update_pos_with_only_speed(&md_cc_ac_pos_c);
    }

    if (m_state != s_return_home_state || m_action_step == RETURN_STEP_FLY) {
        update_wm_clsn(m_with_mesh_clsn, 0);
    }

    if (m_state == s_bombking_chase_state || m_state == s_walk_home_state) {
        if (m_with_mesh_clsn.is_on_wall() != 0 || m_with_mesh_clsn.is_on_ground() == 0
            || (m_arena_pos.y - FX32_CONST(40)) > m_pos.y) {
            king_bob_omb_set_state(s_return_home_state);
        }
    }

    {
        FxVec3 v;
        v.x = s_collision_sphere_offset.x;
        v.y = s_collision_sphere_offset.y;
        v.z = s_collision_sphere_offset.z;
        md_cc_ac_pos_c.set_pos_relative_to_actor(v);
    }
    {
        FxVec3 v;
        v.x = s_collision_sphere_offset.x;
        v.y = s_collision_sphere_offset.y;
        v.z = s_collision_sphere_offset.z;
        md_cc_ac_pos_c2.set_pos_relative_to_actor(v);
    }
    md_cc_ac_pos_c.clear();
    md_cc_ac_pos_c.refresh_frame();
    md_cc_ac_pos_c2.clear();
    md_cc_ac_pos_c2.refresh_frame();

    update_hand_matrix();
    update_shadow();
    return 1;
}

int daBombking_c::init_resources()
{
    BMDFile* f;
    FxVec3 v0;
    FxVec3 v1;
    int i;
    f = dExtSimpleModel_c::load_file(g_bombking_model_file);
    m_blend_anm_model.set_file(f, 1, 1);
    m_shadow_model.init_cylinder();
    dExtFrameCtrl_c::load_file(g_bombking_getup_animation_file);
    dExtFrameCtrl_c::load_file(g_bombking_damage_animation_file);
    dExtFrameCtrl_c::load_file(g_bombking_jump_animation_file);
    dExtFrameCtrl_c::load_file(g_bombking_jumped_animation_file);
    dExtFrameCtrl_c::load_file(g_bombking_lift_animation_file);
    dExtFrameCtrl_c::load_file(g_bombking_struggle_animation_file);
    dExtFrameCtrl_c::load_file(g_bombking_throw_animation_file);
    dExtFrameCtrl_c::load_file(g_bombking_wait1_animation_file);
    dExtFrameCtrl_c::load_file(g_bombking_wait2_animation_file);
    dExtFrameCtrl_c::load_file(g_bombking_walk1_animation_file);
    dExtFrameCtrl_c::load_file(g_bombking_walk2_animation_file);
    dExtFrameCtrl_c::load_file(g_bombking_start_animation_file);
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    v0.x = s_collision_sphere_offset.x;
    v0.y = s_collision_sphere_offset.y;
    v0.z = s_collision_sphere_offset.z;
    md_cc_ac_pos_c.init(
            this,
            v0,
            FX32_CONST(120),
            FX32_CONST(200),
            DCC_CHAR_PROJECTILE | DCC_ENEMY,
            DCC_EGG | DCC_EXPLOSION | DCC_ENEMY
    );
    v1.x = s_collision_sphere_offset.x;
    v1.y = s_collision_sphere_offset.y;
    v1.z = s_collision_sphere_offset.z;
    md_cc_ac_pos_c2.init(
            this,
            v1,
            FX32_CONST(200),
            FX32_CONST(200),
            DCC_ENEMY,
            DCC_GRAB | DCC_EGG | DCC_EXPLOSION | DCC_ENEMY
    );
    m_unused_alpha = BK_OPACITY_FULL;
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_arena_pos.x = FX32_CONST(2845);
    m_arena_pos.y = FX32_CONST(4192);
    m_arena_pos.z = -FX32_CONST(4587);
    m_with_mesh_clsn.init(this, FX32_CONST(400), FX32_CONST(400), 0, 0);
    m_with_mesh_clsn.set_water_track_flag();
    m_anim_speed = 1;
    m_health = BK_MAX_HEALTH;
    mStarID = create_param & BK_STAR_ID_MASK;
    m_star_tracked = track_star(mStarID, BK_STAR_MARKER_TYPE);
    for (i = 0; i < BK_NUM_BOMB_SLOTS; i++) {
        m_spawned_id[i] = 0;
        m_spawned_thrown[i] = 0;
    }
    m_phase = ((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x1e) & 1;
    m_phase = m_phase + 1;
    m_init_angle_y = m_angle.y;
    king_bob_omb_set_state(&s_inactive_state);
    return 1;
}

s32 daBombking_c::on_aimed_at_with_egg()
{
    return FX32_CONST(250);
}

daBombking_c* da_bombking_c_class_init(void)
{
    return new daBombking_c();
}

SpawnInfo<daBombking_c> g_profile_bombking = {
    da_bombking_c_class_init, 0x00bd, 0x002c, 0x10000003, 0x00000000, 0x00190000, 0x01fa0000, 0x01fa0000,
};
