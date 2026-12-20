enum EyerokAssetId {
    ASSET_IWANTE_KCL = 0x0332,
    ASSET_IWANTE_CLOSE_L_BTP = 0x0333,
    ASSET_IWANTE_CLOSE_R_BTP = 0x0334,
    ASSET_IWANTE_DAMAGE_L_BCA = 0x0335,
    ASSET_IWANTE_DAMAGE_R_BCA = 0x0336,
    ASSET_IWANTE_DEAD_L_BCA = 0x0337,
    ASSET_IWANTE_DEAD_R_BCA = 0x0338,
    ASSET_IWANTE_DUMMY_BMD = 0x0339,
    ASSET_IWANTE_LHAND_BMD = 0x033a,
    ASSET_IWANTE_MOVE_L_KCL = 0x033b,
    ASSET_IWANTE_MOVE_R_KCL = 0x033c,
    ASSET_IWANTE_OPEN_L_BTP = 0x033d,
    ASSET_IWANTE_OPEN_R_BTP = 0x033e,
    ASSET_IWANTE_RHAND_BMD = 0x033f,
    ASSET_IWANTE_WAIT_END_L_BCA = 0x0340,
    ASSET_IWANTE_WAIT_END_R_BCA = 0x0341,
    ASSET_IWANTE_WAIT_L_BCA = 0x0342,
    ASSET_IWANTE_WAIT_L_KCL = 0x0343,
    ASSET_IWANTE_WAIT_R_BCA = 0x0344,
    ASSET_IWANTE_WAIT_R_KCL = 0x0345,
    ASSET_IWANTE_WAKE_UP_L_BCA = 0x0346,
    ASSET_IWANTE_WAKE_UP_R_BCA = 0x0347
};

#pragma defer_codegen off

#include "game/actors/boss/eyerok.h"
#include "base_types.h"
#include "engine/collision/terrain_world.h"
#include "game/game_common.h"
#include "menu/message/message_decls.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_texture_pattern.h"
#include "game/player/player_actor.h"
#include "menu/message/message_screen.h"
#include "game/camera/camera.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/course_random.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define IWANTE_STAR_MARKER_TYPE 2
#define IWANTE_STAR_SPAWN_HOW 4
#define IWANTE_HIT_DEFEATED 2
#define IWANTE_FOLLOW_ENTERED_WAIT 3
#define IWANTE_TURN_DIV 2
#define IWANTE_BLINK_WAIT_RAND_MASK 0xf
#define IWANTE_BLINK_WAIT_MIN_FRAMES 50
#define IWANTE_DEFEAT_STOP_FRAME 12
#define IWANTE_BOTH_HANDS_DEFEATED IWANTE_NUM_HANDS
#define IWANTE_HOP_WAIT_FRAMES 0xf
#define IWANTE_HOP_COUNT 3
#define IWANTE_HITTABLE_WAIT_FRAMES 0x14
#define IWANTE_DUST_Z_CENTER 0x7e
#define IWANTE_DUST_Z_RAND_MASK 0x3f
#define IWANTE_DUST_SIDE_RAND_MASK 3
#define IWANTE_DUST_SIDE_STEP 0x28
#define IWANTE_DUST_RISE_PER_PUFF 10
#define IWANTE_DUST_BASE_HEIGHT 0x23
#define IWANTE_DEATH_DUST_RAND_MASK 7
#define IWANTE_DEATH_DUST_STEP 0x1e
#define IWANTE_DEATH_DUST_CENTER 0x69

#define IWANTE_FLAGS_BASE 0x10000000

#define IWANTE_UPDATE_TEXTURE_PATTERN_TEX_TIMER_FRAMES 8
#define IWANTE_HAND_PATTERN6_EXECUTE_TIMER1_FRAMES 0x24
#define IWANTE_BODY_PATTERN_RUNNING_EXECUTE_TIMER2_FRAMES 0x64
#define IWANTE_BODY_PATTERN5_ENTER_TIMER1_FRAMES 30
#define IWANTE_BODY_PATTERN4_EXECUTE_TIMER2_FRAMES 0x1e
#define IWANTE_BODY_PATTERN4_ENTER_TIMER1_FRAMES 30
#define IWANTE_BODY_DECISION_EXECUTE_TIMER2_FRAMES 0x64
#define IWANTE_INIT_RESOURCES_TIMER2_FRAMES 0x64

#define IWANTE_PART_IDX_PARAM_MASK 0xFF
#define IWANTE_STAR_ID_PARAM_SHIFT 0xC
#define IWANTE_STAR_ID_PARAM_MASK 0xF

#define IWANTE_NUM_DUST_PUFFS 20
#define IWANTE_HORZ_ACCEL_STEP_MAX 0x2710

#define IWANTE_BLEND_FRAMES 4

#define IWANTE_CLSN_SCALE 0x199

#define IWANTE_POS_SHIFT 3

#define IWANTE_SHADOW_ALPHA 15

#define IWANTE_NUM_HANDS 2
#define IWANTE_SPECIAL_PATTERN_PICKS 3
#define IWANTE_HAND_HIT_POINTS 3
#define IWANTE_PART_IDX_UNSET 0xFF
#define IWANTE_ARENA_X_EXTENT 800
#define IWANTE_ARENA_X_EXTENT_HAND_2 900
#define IWANTE_ARENA_X_WIDEN 80
#define IWANTE_ARENA_Z_MIN (-FX32_CONST(3841))
#define IWANTE_ARENA_Z_MAX (-FX32_CONST(1850))
#define IWANTE_ARENA_Z_WIDEN FX32_CONST(140)
#define IWANTE_FLAGS_STEP 0x2000000
#define IWANTE_ARRIVE_WAIT_FRAMES 10
#define IWANTE_LATE_HAND_WAIT_FRAMES 0x12
#define IWANTE_NEAR_PLAYER_WAIT_FRAMES 0x24
#define IWANTE_ACCEL_STEP_SLOW 0x1a
#define IWANTE_ACCEL_STEP_FAST 0x130
#define IWANTE_DUST_PARTICLE_A 0x13a
#define IWANTE_DUST_PARTICLE_B 0x13b
#define IWANTE_DUST_CYCLE_FRAMES 38

#define P9_STEP_LOWER 0
#define P9_STEP_AIM 1
#define P9_STEP_HIT 2
#define P9_STEP_RESTORE_COLLISION 3
#define P9_STEP_RETURN 4
#define P9_STEP_WAIT_PHASE_END 5

#define P8_STEP_PICK_TARGET 0
#define P8_STEP_FLY 1
#define P8_STEP_CLOSE_IN 2
#define P8_STEP_HOP 3
#define P8_STEP_WAIT_OTHER_HAND 4
#define P8_STEP_WAIT_PHASE_END 5

#define P7_STEP_PICK_TARGET 0
#define P7_STEP_FLY 1
#define P7_STEP_DESCEND 2
#define P7_STEP_SIDEWAYS_RUN 3
#define P7_STEP_WAIT_HITTABLE 4
#define P7_STEP_HIT 5
#define P7_STEP_RESTORE 6
#define P7_STEP_RETURN 7
#define P7_STEP_WAIT_PHASE_END 8

#define P6_STEP_PICK_TARGET 0
#define P6_STEP_WALK 1
#define P6_STEP_SIDEWAYS_RUN 2
#define P6_STEP_WAIT_HITTABLE 3
#define P6_STEP_HIT 4
#define P6_STEP_RESTORE 5
#define P6_STEP_RETURN 6
#define P6_STEP_WAIT_PHASE_END 7

#define P5_STEP_HOP 0
#define P5_STEP_LAND 1
#define P5_STEP_WAIT_HITTABLE 2
#define P5_STEP_HIT 3
#define P5_STEP_RESTORE 4
#define P5_STEP_WAIT_PHASE_END 5

#define P4_STEP_HOP 0
#define P4_STEP_LAND 1

#define MFLAG_OFF_SCREEN 0x8

enum {
    ACTOR_IWANTE = 176,
    ACTOR_PLAYER = 191
};

enum {
    PART_MAIN = 0,
    PART_HAND_1 = 1,
    PART_HAND_2 = 2,
    HANDS_BOTH = 3
};

enum {
    PHASE_DORMANT = 1,
    PHASE_RISE = 2,
    PHASE_REST = 3,
    ATTACK_PATTERN_4 = 4,
    ATTACK_PATTERN_5 = 5,
    ATTACK_PATTERN_6 = 6,
    ATTACK_PATTERN_7 = 7,
    ATTACK_PATTERN_8 = 8,
    ATTACK_PATTERN_9 = 9
};

enum {
    HIT_BY_MEGA = 0x10,
    HIT_BY_SPIN_OR_POUND = 0x20,
    HIT_BY_PUNCH = 0x40,
    HIT_BY_KICK = 0x80,
    HIT_BY_BREAKDANCE = 0x100,
    HIT_BY_SLIDE_KICK = 0x200,
    HIT_BY_DIVE = 0x400,
    HIT_BY_EGG = 0x2000,
    HIT_BY_FIRE = 0x40000,
    HIT_BY_HAND_VULNERABLE = 0x427e0
};

enum {
    SE_ANIM_FRAME_0 = 0x140,
    SE_HAND_HIT = 0x141,
    SE_HAND_DEFEATED = 0x142,
    SE_LANDING = 0x143,
    SE_START_MOVING = 0x144,
    SE_TALK_STARTED = 0x145,
    SE_DEFEAT_POOF = 0x146
};

enum {
    MSG_BEFORE_FIGHT = 0xb8,
    MSG_AFTER_FIGHT = 0xb9
};

typedef int (daIwante_c::*eyerok_pmf)();

struct EyerokState {
    eyerok_pmf enter;
    eyerok_pmf m_run;
};
struct CLPSBlock;

extern CollisionFileRef g_iwante_move_r_collision_file;
extern CollisionFileRef g_iwante_wait_l_collision_file;
extern CollisionFileRef g_iwante_collision_file;
extern TexPatternFileRef g_iwante_open_l_texture_sequence_file;
extern CollisionFileRef g_iwante_wait_r_collision_file;
extern TexPatternFileRef g_iwante_close_l_texture_sequence_file;
extern AnimationFileRef g_iwante_wait_r_animation_file;
extern ModelFileRef g_iwante_rhand_model_file;
extern AnimationFileRef g_iwante_wait_end_l_animation_file;
extern AnimationFileRef g_iwante_damage_l_animation_file;
extern AnimationFileRef g_iwante_wait_l_animation_file;
extern ModelFileRef g_iwante_dummy_model_file;
extern AnimationFileRef g_iwante_wake_up_l_animation_file;
extern AnimationFileRef g_iwante_wake_up_r_animation_file;
extern AnimationFileRef g_iwante_damage_r_animation_file;
extern AnimationFileRef g_iwante_dead_r_animation_file;
extern AnimationFileRef g_iwante_wait_end_r_animation_file;
extern TexPatternFileRef g_iwante_open_r_texture_sequence_file;
extern AnimationFileRef g_iwante_dead_l_animation_file;
extern CollisionFileRef g_iwante_move_l_collision_file;
extern ModelFileRef g_iwante_lhand_model_file;
extern TexPatternFileRef g_iwante_close_r_texture_sequence_file;

extern unsigned char s_pattern8_hands;
extern unsigned char s_fight_phase;

extern unsigned char s_completion_count;

extern unsigned char s_hands_ready;

extern unsigned char s_picked_hand_toggle;

unsigned char s_hands_alive = HANDS_BOTH;

int s_special_pattern_threshold = 1;

extern int s_hand_hit_volume_offset[];

extern EyerokState s_body_pattern5_state;
extern EyerokState s_body_pattern6_state;
extern EyerokState s_hand_pattern7_state;
extern EyerokState s_body_pattern7_state;
extern EyerokState s_body_pattern8_state;
extern EyerokState s_hand_pattern8_state;
extern EyerokState s_body_pattern9_state;
extern EyerokState s_body_pattern_running_state;
extern EyerokState s_hand_pattern9_state;
extern EyerokState s_hand_rise_state;
extern EyerokState s_hand_waiting_state;
extern EyerokState s_hand_defeat_state;
extern EyerokState s_hand_pattern4_state;
extern EyerokState s_body_dormant_state;
extern EyerokState s_body_talk_state;
extern EyerokState s_hand_pattern5_state;
extern EyerokState s_body_decision_state;
extern EyerokState s_body_pattern4_state;
extern EyerokState s_hand_pattern6_state;

extern CLPSBlock s_iwante_clps2;
extern CLPSBlock s_iwante_clps1;
extern CLPSBlock s_iwante_clps4;
extern CLPSBlock s_iwante_clps0;
extern CLPSBlock s_iwante_clps3;

extern dCamera_c* g_camera;

extern "C" int angle_delta(int a, int b);
extern "C" int approach_angle(s16* angle, s16 target, int a, int b, int max);
extern "C" int camera_ease_out_toward(void* cam, void* output, void* target);
extern "C" void sound_set_range0(void);
extern "C" void sound_set_range4(void);
void play_bank3_sound_at_position(unsigned int a, const FxVec3* p);

extern "C" void hold_d_a_iwante(void* self, void* kcl, void* mtx, int fix, short s, void* clps);

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

daIwante_c::~daIwante_c()
{ }

int daIwante_c::check_attacked()
{
    daPly_c* actor;
    int flags;
    int hit;
    unsigned int id;

    id = md_cc_ac_pos_c.other_owner;
    if (id != 0) {
        actor = static_cast<daPly_c*>(dActor_c::find_with_id(id));
        if (actor == 0)
            return 0;

        if (angle_delta(m_angle.y, horz_angle_to_c_player()) >= DEG(90))
            return 0;

        hit = 0;
        flags = md_cc_ac_pos_c.hit_flags;
        if (is_player_actor(actor)) {
            if (actor->m_is_metal == 1) {
                (m_hit_points)--;
                hit = 1;
            }
            if (flags & HIT_BY_MEGA) {
                (m_hit_points)--;
                if (m_hit_points <= 0)
                    actor->inc_mega_kill_count();
                hit = 1;
            }
        }

        if (hit == 0) {
            if (flags & HIT_BY_HAND_VULNERABLE) {
                if (flags & HIT_BY_PUNCH) {
                    if (actor->create_param == PLAYER_CHAR_WARIO)
                        (m_hit_points)--;
                }
                if (flags & HIT_BY_FIRE)
                    m_dust_counter = 1;
                (m_hit_points)--;
                hit = 1;
            }
        }

        if (hit != 0) {
            if (m_hit_points > 0) {
                if (m_part_idx == PART_HAND_2) {
                    m_blend_anm_model.set_anim(
                            *(BCAFile*)g_iwante_damage_l_animation_file.file_ptr,
                            IWANTE_BLEND_FRAMES,
                            ANIM_PLAY_ONCE,
                            FX32_ONE,
                            0
                    );
                    m_texture_sequence.set_file(
                            *(BTPFile*)g_iwante_close_l_texture_sequence_file.file_ptr,
                            ANIM_PLAY_ONCE,
                            FX32_ONE,
                            0
                    );
                } else {
                    m_blend_anm_model.set_anim(
                            *(BCAFile*)g_iwante_damage_r_animation_file.file_ptr,
                            IWANTE_BLEND_FRAMES,
                            ANIM_PLAY_ONCE,
                            FX32_ONE,
                            0
                    );
                    m_texture_sequence.set_file(
                            *(BTPFile*)g_iwante_close_r_texture_sequence_file.file_ptr,
                            ANIM_PLAY_ONCE,
                            FX32_ONE,
                            0
                    );
                }
                play_bank3_sound_at_position(SE_HAND_HIT, &m_cam_space_pos);
                return 1;
            }

            {
                u8 x = s_completion_count;
                u8 y = s_hands_alive;
                int side = m_part_idx;
                s_hands_alive = (u8)(y ^ side);
                s_completion_count = (u8)(x + 1);
                s_special_pattern_threshold = -IWANTE_SPECIAL_PATTERN_PICKS;
            }
            play_bank3_sound_at_position(SE_HAND_DEFEATED, &m_cam_space_pos);
            set_state(&s_hand_defeat_state);
            return IWANTE_HIT_DEFEATED;
        }
    }
    return 0;
}

void daIwante_c::set_rest_hit_volume()
{
    md_cc_ac_pos_c.flags |= DCC_CHAR_MOVEMENT;
    md_cc_ac_pos_c.radius = FX32_CONST(100);
    md_cc_ac_pos_c.height = FX32_CONST(100);
    s_hand_hit_volume_offset[0] = 0;
    s_hand_hit_volume_offset[1] = FX32_CONST(32);
    s_hand_hit_volume_offset[2] = -FX32_CONST(16);
}

void daIwante_c::set_pound_hit_volume()
{
    md_cc_ac_pos_c.flags &= ~DCC_CHAR_MOVEMENT;
    md_cc_ac_pos_c.radius = FX32_CONST(156);
    md_cc_ac_pos_c.height = FX32_CONST(356);
    if (m_part_idx == PART_HAND_2)
        s_hand_hit_volume_offset[0] = FX32_CONST(85);
    else
        s_hand_hit_volume_offset[0] = -FX32_CONST(85);
    s_hand_hit_volume_offset[1] = -FX32_CONST(192);
    s_hand_hit_volume_offset[2] = FX32_CONST(128);
}

void daIwante_c::update_texture_pattern()
{
    dec_if_above0_short(&m_tex_timer);
    if (m_tex_timer != 0)
        return;
    if (m_tex_phase == 0) {
        if (m_part_idx == PART_HAND_2)
            m_texture_sequence.set_file(
                    *(BTPFile*)g_iwante_open_l_texture_sequence_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
        else
            m_texture_sequence.set_file(
                    *(BTPFile*)g_iwante_open_r_texture_sequence_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
        m_tex_timer
                = (((unsigned int)random_int_internal(&g_actor_rng.value) >> 8) & IWANTE_BLINK_WAIT_RAND_MASK)
                        * 2
                + IWANTE_BLINK_WAIT_MIN_FRAMES;
    } else {
        if (m_part_idx == PART_HAND_2)
            m_texture_sequence.set_file(
                    *(BTPFile*)g_iwante_close_l_texture_sequence_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
        else
            m_texture_sequence.set_file(
                    *(BTPFile*)g_iwante_close_r_texture_sequence_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
        m_tex_timer = IWANTE_UPDATE_TEXTURE_PATTERN_TEX_TIMER_FRAMES;
    }
    m_tex_phase ^= 1;
}

void daIwante_c::begin_vulnerable()
{
    if (m_state_work1 != 0)
        return;
    if ((unsigned short)(m_blend_anm_model.curr_frame >> 0xc) != 0)
        return;
    md_cc_ac_pos_c.vuln_flags |= HIT_BY_HAND_VULNERABLE | HIT_BY_MEGA;
    m_flags = IWANTE_FLAGS_BASE;
    md_cc_ac_pos_c.flags |= DCC_CHAR_MOVEMENT;
    if (m_part_idx == PART_HAND_2) {
        m_blend_anm_model.set_anim(
                *(BCAFile*)g_iwante_wait_l_animation_file.file_ptr,
                IWANTE_BLEND_FRAMES,
                ANIM_LOOP,
                FX32_ONE,
                0
        );
    } else {
        m_blend_anm_model.set_anim(
                *(BCAFile*)g_iwante_wait_r_animation_file.file_ptr,
                IWANTE_BLEND_FRAMES,
                ANIM_LOOP,
                FX32_ONE,
                0
        );
    }
    m_state_work1 = 1;
}

void daIwante_c::end_vulnerable()
{
    if (m_part_idx == PART_HAND_2) {
        m_blend_anm_model.set_anim(
                *(BCAFile*)g_iwante_wait_end_l_animation_file.file_ptr,
                IWANTE_BLEND_FRAMES,
                ANIM_PLAY_ONCE,
                FX32_ONE,
                0
        );
        m_texture_sequence.set_file(
                *(BTPFile*)g_iwante_close_l_texture_sequence_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
        );
    } else {
        m_blend_anm_model.set_anim(
                *(BCAFile*)g_iwante_wait_end_r_animation_file.file_ptr,
                IWANTE_BLEND_FRAMES,
                ANIM_PLAY_ONCE,
                FX32_ONE,
                0
        );
        m_texture_sequence.set_file(
                *(BTPFile*)g_iwante_close_r_texture_sequence_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
        );
    }
    m_blend_anm_model.speed = FX32_ONE;
    {
        u32* p = &md_cc_ac_pos_c.vuln_flags;
        *p = *p & (~(HIT_BY_HAND_VULNERABLE | HIT_BY_MEGA) | HIT_BY_SPIN_OR_POUND);
        m_flags = 0;
    }
}

void daIwante_c::set_lowered_pose()
{
    if (m_part_idx == PART_HAND_2) {
        m_blend_anm_model.set_anim(
                *(BCAFile*)g_iwante_wait_end_l_animation_file.file_ptr,
                IWANTE_BLEND_FRAMES,
                ANIM_PLAY_ONCE,
                FX32_ONE,
                0
        );
        m_texture_sequence.set_file(
                *(BTPFile*)g_iwante_open_l_texture_sequence_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
        );
    } else {
        m_blend_anm_model.set_anim(
                *(BCAFile*)g_iwante_wait_end_r_animation_file.file_ptr,
                IWANTE_BLEND_FRAMES,
                ANIM_PLAY_ONCE,
                FX32_ONE,
                0
        );
        m_texture_sequence.set_file(
                *(BTPFile*)g_iwante_open_r_texture_sequence_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
        );
    }

    if (m_mesh_collider2.is_enabled() != 0)
        m_mesh_collider2.disable();

    if (m_part_idx == PART_HAND_1) {
        m_mesh_collider2.set_file(
                (KCLFile*)(g_iwante_wait_r_collision_file.file_ptr),
                m_clsn_mat2,
                IWANTE_CLSN_SCALE,
                m_angle.y,
                s_iwante_clps0
        );
    } else {
        m_mesh_collider2.set_file(
                (KCLFile*)(g_iwante_wait_l_collision_file.file_ptr),
                m_clsn_mat2,
                IWANTE_CLSN_SCALE,
                m_angle.y,
                s_iwante_clps1
        );
    }

    m_mesh_collider2.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_mesh_collider2.set_stood_on_callback(&on_stood_upon);
    m_mesh_collider2.set_filter_by_move_dir();
    m_mesh_collider2.enable_for(this);

    {
        int n = m_blend_anm_model.get_frame_count();
        m_blend_anm_model.curr_frame = ((unsigned int)((n - 1) << 0x10)) >> 4;
        m_blend_anm_model.speed = -FX32_ONE;
    }
}

int daIwante_c::wait_for_hands_ready()
{
    if (m_sub_state == 0) {
        if (s_hands_ready != HANDS_BOTH)
            return 0;
        m_sub_state = 1;
        s_hands_ready = 0;
    }
    return 1;
}

int daIwante_c::follow_phase()
{
    unsigned char m;
    if (m_vert_accel != 0)
        return 0;
    m = s_fight_phase;
    if (m == PHASE_REST) {
        if (m_state != &s_hand_waiting_state) {
            set_state(&s_hand_waiting_state);
            return IWANTE_FOLLOW_ENTERED_WAIT;
        }
    }
    if ((unsigned char)(m + 0xfc) <= 5 && m_state == &s_hand_waiting_state) {
        if (m == ATTACK_PATTERN_4) {
            set_state(&s_hand_pattern4_state);
            return s_fight_phase;
        }
        if (m == ATTACK_PATTERN_5) {
            set_state(&s_hand_pattern5_state);
            return s_fight_phase;
        }
        if (m == ATTACK_PATTERN_6) {
            set_state(&s_hand_pattern6_state);
            return s_fight_phase;
        }
        if (m == ATTACK_PATTERN_7) {
            set_state(&s_hand_pattern7_state);
            return s_fight_phase;
        }
        if (m == ATTACK_PATTERN_8) {
            set_state(&s_hand_pattern8_state);
            return s_fight_phase;
        }
        if (m == ATTACK_PATTERN_9) {
            set_state(&s_hand_pattern9_state);
            return s_fight_phase;
        }
    }
    return 0;
}

int daIwante_c::get_player_depth_band()
{
    daPly_c* p = closest_player();
    FxVec3 player_pos = p->m_pos;
    int z = player_pos.z;
    if (z < -FX32_CONST(3154))
        return -FX32_CONST(3154);
    if (z < -FX32_CONST(2896))
        return -FX32_CONST(2896);
    if (z >= -FX32_CONST(2664))
        return 0;
    return -FX32_CONST(2664);
}

void daIwante_c::pound_ground(int strength)
{
    g_camera->shake_from_point(&m_pos, strength);
    FxVec3 saved = m_pos;
    if (m_part_idx == PART_HAND_1)
        m_pos.x -= FX32_CONST(128);
    else
        m_pos.x += FX32_CONST(128);
    m_pos.z += FX32_CONST(128);
    huge_landing_dust(true);
    play_bank3_sound_at_position(SE_LANDING, &m_cam_space_pos);
    m_pos = saved;
}

int daIwante_c::clamp_to_arena()
{
    int b1 = IWANTE_ARENA_X_EXTENT;
    int lo = -IWANTE_ARENA_X_EXTENT;
    int ip = m_part_idx;
    if (ip == PART_HAND_2) {
        b1 = IWANTE_ARENA_X_EXTENT_HAND_2;
        lo = -IWANTE_ARENA_X_EXTENT_HAND_2;
    }
    unsigned char flag = s_hands_alive;
    int v = m_pos.x;
    if (flag != HANDS_BOTH)
        lo -= IWANTE_ARENA_X_WIDEN;
    lo = lo << 0xc;
    if (v < lo) {
        m_pos.x = lo;
        m_horz_speed = 0;
        return 1;
    }
    b1 = IWANTE_ARENA_X_EXTENT;
    if (ip == PART_HAND_1)
        b1 = IWANTE_ARENA_X_EXTENT_HAND_2;
    if (flag != HANDS_BOTH)
        b1 += IWANTE_ARENA_X_WIDEN;
    b1 = b1 << 0xc;
    if (v > b1) {
        m_pos.x = b1;
        m_horz_speed = 0;
        return 1;
    }
    int z = m_pos.z;
    int n = IWANTE_ARENA_Z_MIN;
    if (z < n) {
        m_pos.z = n;
        m_horz_speed = 0;
        return 1;
    }
    n = IWANTE_ARENA_Z_MAX;
    if (flag != HANDS_BOTH)
        n += IWANTE_ARENA_Z_WIDEN;
    if (z > n) {
        m_pos.z = n;
        m_horz_speed = 0;
        return 1;
    }
    return 0;
}

int daIwante_c::hand_defeat_execute()
{
    if (((unsigned int)(m_blend_anm_model.curr_frame << 4) >> 0x10) > IWANTE_DEFEAT_STOP_FRAME) {
        m_horz_speed = 0;
    }
    if (m_blend_anm_model.finished() != 0) {
        ParticleFx::EffectSystem::new_simple(PTCL_EYEROK_DEFEAT_A, m_pos.x, m_pos.y, m_pos.z);
        ParticleFx::EffectSystem::new_simple(PTCL_EYEROK_DEFEAT_B, m_pos.x, m_pos.y, m_pos.z);
        {
            FxVec3 v;
            v.x = m_pos.x;
            v.y = m_pos.y;
            v.z = m_pos.z;
            triple_poof_dust_at(v);
        }
        play_bank3_sound_at_position(SE_DEFEAT_POOF, &m_cam_space_pos);
        mark_for_destruction();
    }
    return 1;
}

int daIwante_c::hand_defeat_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    m_sub_state = 0;
    m_horz_speed = -FX32_CONST(10);
    if (m_part_idx == PART_HAND_2) {
        m_blend_anm_model.set_anim(
                *(BCAFile*)g_iwante_dead_l_animation_file.file_ptr,
                IWANTE_BLEND_FRAMES,
                ANIM_PLAY_ONCE,
                FX32_ONE,
                0
        );
    } else {
        m_blend_anm_model.set_anim(
                *(BCAFile*)g_iwante_dead_r_animation_file.file_ptr,
                IWANTE_BLEND_FRAMES,
                ANIM_PLAY_ONCE,
                FX32_ONE,
                0
        );
    }
    return 1;
}

int daIwante_c::hand_pattern9_execute()
{
    FxVec3 input, output;
    s16 ang;
    int r;

    switch (m_sub_state) {
        case P9_STEP_LOWER:
            set_lowered_pose();
            m_sub_state = P9_STEP_AIM;
            break;

        case P9_STEP_AIM:
            if (m_state_work1 == 0) {
                daPly_c* p = closest_player();
                if (p != 0) {
                    FxVec3* pp = &p->m_pos;
                    m_target_pos.x = pp->x;
                    m_target_pos.y = pp->y;
                    m_target_pos.z = pp->z;

                    input.x = 0;
                    input.y = 0;
                    input.z = 0;
                    output.x = 0;
                    output.y = 0;
                    output.z = 0;
                    input.z = FX32_CONST(1000);

                    ang = vec3_horz_angle(&m_pos, &m_target_pos);
                    matrix4_x3_from_rotation_y(&g_scratch_mtx, ang);
                    MTX_MultVec43(&input, &g_scratch_mtx, &output);

                    m_target_pos.x += output.x;
                    m_target_pos.z += output.z;
                }

                if ((unsigned short)(m_blend_anm_model.curr_frame >> 0xc) == 0)
                    play_bank3_sound_at_position(SE_ANIM_FRAME_0, &m_cam_space_pos);

                if ((unsigned short)(m_blend_anm_model.curr_frame >> 0xc) == 0) {
                    begin_vulnerable();
                    play_bank3_sound_at_position(SE_START_MOVING, &m_cam_space_pos);
                }

                ang = vec3_horz_angle(&m_pos, &m_target_pos);
                approach_angle(&m_angle.y, ang, IWANTE_TURN_DIV, DEG(5.625), DEG(2.8125));
            }

            if (m_state_work1 == 1) {
                r = check_attacked();
                if (r != 0) {
                    if (r == 1)
                        m_sub_state = P9_STEP_HIT;
                    break;
                }
                vec3_approach_horz(&m_pos, &m_target_pos, FX32_CONST(55));
                if (clamp_to_arena() == 1 || vec3_horz_dist(&m_pos, &m_target_pos) <= FX32_CONST(55)) {
                    end_vulnerable();
                    m_sub_state = P9_STEP_RESTORE_COLLISION;
                }
            }
            break;

        case P9_STEP_RESTORE_COLLISION:
            if (m_blend_anm_model.finished() != 0) {
                if (m_mesh_collider2.is_enabled() != 0)
                    m_mesh_collider2.disable();
                if (m_part_idx == PART_HAND_1)
                    m_mesh_collider2.set_file(
                            (KCLFile*)(g_iwante_move_r_collision_file.file_ptr),
                            m_clsn_mat2,
                            IWANTE_CLSN_SCALE,
                            m_angle.y,
                            s_iwante_clps2
                    );
                else
                    m_mesh_collider2.set_file(
                            (KCLFile*)(g_iwante_move_l_collision_file.file_ptr),
                            m_clsn_mat2,
                            IWANTE_CLSN_SCALE,
                            m_angle.y,
                            s_iwante_clps3
                    );
                m_mesh_collider2.set_before_clsn_callback(&dBgW::update_pos_with_transform);
                m_mesh_collider2.set_stood_on_callback(&on_stood_upon);
                m_mesh_collider2.set_filter_by_move_dir();
                m_mesh_collider2.enable_for(this);
                m_sub_state = P9_STEP_RETURN;
            }
            break;

        case P9_STEP_HIT:
            if (m_blend_anm_model.finished() != 0) {
                end_vulnerable();
                m_sub_state = P9_STEP_RESTORE_COLLISION;
            }
            break;

        case P9_STEP_RETURN:
            set_rest_hit_volume();
            approach_angle(&m_angle.y, 0, IWANTE_TURN_DIV, DEG(5.625), DEG(2.8125));
            vec3_approach_horz(&m_pos, &m_rest_pos, FX32_CONST(55));
            if (vec3_horz_dist(&m_pos, &m_rest_pos) <= FX32_CONST(55)) {
                m_pos.x = m_rest_pos.x;
                m_pos.y = m_rest_pos.y;
                m_pos.z = m_rest_pos.z;
                s_completion_count = IWANTE_BOTH_HANDS_DEFEATED;
                m_angle.y = 0;
                m_sub_state = P9_STEP_WAIT_PHASE_END;
            }
            break;

        case P9_STEP_WAIT_PHASE_END:
            if (s_fight_phase != ATTACK_PATTERN_9)
                set_state(&s_hand_waiting_state);
            break;
    }
    return 1;
}

int daIwante_c::hand_pattern9_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    m_sub_state = P9_STEP_LOWER;
    return 1;
}

int daIwante_c::hand_pattern8_execute()
{
    switch (m_sub_state) {
        case P8_STEP_PICK_TARGET: {
            daPly_c* p = closest_player();
            if (p == 0)
                break;
            {
                FxVec3* pp = &p->m_pos;
                m_target_pos.x = pp->x;
                m_target_pos.y = pp->y;
                m_target_pos.z = pp->z;
            }
            m_target_pos.z -= FX32_CONST(200);
            if (m_target_pos.z < -FX32_CONST(3154)) {
                m_target_pos.z = -FX32_CONST(3154);
            } else if (m_target_pos.z > -FX32_CONST(1850)) {
                m_target_pos.z = -FX32_CONST(1850);
            }
            if (s_hands_ready == PART_HAND_1) {
                m_prev_angle.y = -DEG(90);
                m_target_pos.x = FX32_CONST(820);
                if (m_part_idx == PART_HAND_1) {
                    m_target_pos.x -= FX32_CONST(242);
                }
            } else {
                m_prev_angle.y = DEG(90);
                m_target_pos.x = -FX32_CONST(370);
                if (m_part_idx == PART_HAND_1) {
                    m_target_pos.x -= FX32_CONST(242);
                }
            }
            play_bank3_sound_at_position(SE_START_MOVING, &m_cam_space_pos);
            m_target_pos.y = m_rest_pos.y + FX32_CONST(450);
            m_sub_state = P8_STEP_FLY;
            break;
        }
        case P8_STEP_FLY:
            approach_linear(m_pos, m_target_pos, FX32_CONST(40));
            if (vec3_dist(&m_pos, &m_target_pos) > FX32_CONST(40))
                break;
            m_pos.x = m_target_pos.x;
            m_pos.y = m_target_pos.y;
            m_pos.z = m_target_pos.z;
            s_pattern8_hands |= m_part_idx;
            if (s_pattern8_hands != HANDS_BOTH)
                break;
            m_timer1 = IWANTE_ARRIVE_WAIT_FRAMES;
            if (s_hands_ready == PART_HAND_1) {
                if (m_part_idx == PART_HAND_2)
                    m_timer1 = IWANTE_LATE_HAND_WAIT_FRAMES;
            } else {
                if (m_part_idx == PART_HAND_1)
                    m_timer1 = IWANTE_LATE_HAND_WAIT_FRAMES;
            }
            m_target_pos.y = m_rest_pos.y + FX32_CONST(26);
            m_sub_state = P8_STEP_CLOSE_IN;
            break;
        case P8_STEP_CLOSE_IN:
            if (m_timer1 != 0)
                break;
            approach_linear(m_pos, m_target_pos, FX32_CONST(50));
            if (vec3_dist(&m_pos, &m_target_pos) > FX32_CONST(50))
                break;
            m_pos.x = m_target_pos.x;
            m_pos.y = m_target_pos.y;
            m_pos.z = m_target_pos.z;
            pound_ground(FX32_CONST(2000));
            m_timer1 = IWANTE_HOP_WAIT_FRAMES;
            m_sub_state = P8_STEP_HOP;
            break;
        case P8_STEP_HOP: {
            unsigned short st = m_timer1;
            if (st != 0) {
                if (st != 1)
                    break;
                m_speed.y = FX32_CONST(124);
                m_vert_accel = -FX32_CONST(20);
                m_horz_speed = FX32_CONST(30);
                m_flags = IWANTE_FLAGS_STEP;
                break;
            }
            if (m_vert_accel == 0)
                break;
            if (m_rest_pos.y < m_pos.y)
                break;
            m_pos.y = m_rest_pos.y;
            m_speed.y = 0;
            m_vert_accel = 0;
            m_horz_speed = 0;
            pound_ground(FX32_CONST(2000));
            m_timer1 = IWANTE_HOP_WAIT_FRAMES;
            m_state_work0 += 1;
            if (m_state_work0 < IWANTE_HOP_COUNT)
                m_sub_state = P8_STEP_HOP;
            else
                m_sub_state = P8_STEP_WAIT_OTHER_HAND;
            break;
        }
        case P8_STEP_WAIT_OTHER_HAND:
            if (m_timer1 == 1) {
                s_pattern8_hands ^= m_part_idx;
            }
            if (s_pattern8_hands != 0)
                break;
            vec3_approach_horz(&m_pos, &m_rest_pos, FX32_CONST(40));
            if (vec3_horz_dist(&m_pos, &m_rest_pos) > FX32_CONST(40))
                break;
            s_hands_ready = 0;
            m_pos.x = m_rest_pos.x;
            m_pos.y = m_rest_pos.y;
            m_pos.z = m_rest_pos.z;
            s_completion_count += 1;
            m_sub_state = P8_STEP_WAIT_PHASE_END;
            break;
        case P8_STEP_WAIT_PHASE_END:
            if (s_fight_phase == ATTACK_PATTERN_8)
                break;
            m_flags = 0;
            set_state(&s_hand_waiting_state);
            break;
    }
    return 1;
}

int daIwante_c::hand_pattern8_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    s_pattern8_hands = 0;
    m_sub_state = P8_STEP_PICK_TARGET;
    return 1;
}

int daIwante_c::hand_pattern7_execute()
{
    FxVec3 v;

    switch (m_sub_state) {
        case P7_STEP_PICK_TARGET:
            if (s_hands_ready == m_part_idx) {
                daPly_c* p = closest_player();
                if (p != 0) {
                    FxVec3* pp = &p->m_pos;
                    m_target_pos.x = pp->x;
                    m_target_pos.y = pp->y;
                    m_target_pos.z = pp->z;
                    m_target_pos.z -= FX32_CONST(200);
                    if (m_part_idx == PART_HAND_1)
                        m_target_pos.x += FX32_CONST(88);
                    else
                        m_target_pos.x -= FX32_CONST(88);
                    if (m_target_pos.z < -FX32_CONST(3154))
                        m_target_pos.z = -FX32_CONST(3154);
                    else if (m_target_pos.z > -FX32_CONST(1850))
                        m_target_pos.z = -FX32_CONST(1850);
                }
                play_bank3_sound_at_position(SE_START_MOVING, &m_cam_space_pos);
                m_target_pos.y = m_rest_pos.y + FX32_CONST(450);
                m_sub_state = P7_STEP_FLY;
            } else if (m_timer1 == 0) {
                set_lowered_pose();
                m_sub_state = P7_STEP_WAIT_HITTABLE;
            }
            break;
        case P7_STEP_FLY:
            approach_linear(m_pos, m_target_pos, FX32_CONST(40));
            if (vec3_dist(&m_pos, &m_target_pos) <= FX32_CONST(40)) {
                m_timer1 = IWANTE_ARRIVE_WAIT_FRAMES;
                m_flags = IWANTE_FLAGS_STEP;
                m_pos.x = m_target_pos.x;
                m_pos.y = m_target_pos.y;
                m_pos.z = m_target_pos.z;
                m_target_pos.y = m_rest_pos.y;
                m_sub_state = P7_STEP_DESCEND;
            }
            break;
        case P7_STEP_DESCEND:
            if (m_timer1 == 0)
                approach_linear(m_pos, m_target_pos, FX32_CONST(50));
            if (vec3_dist(&m_pos, &m_target_pos) <= FX32_CONST(50)) {
                pound_ground(FX32_CONST(2000));
                m_pos.x = m_target_pos.x;
                m_pos.y = m_target_pos.y;
                m_pos.z = m_target_pos.z;
                m_timer1 = IWANTE_ARRIVE_WAIT_FRAMES;
                m_sub_state = P7_STEP_RETURN;
                if (get_player_depth_band() == 0) {
                    daPly_c* p = closest_player();
                    if (p != 0) {
                        FxVec3* pp = &p->m_pos;
                        v.x = pp->x;
                        v.y = pp->y;
                        v.z = pp->z;
                        m_timer1 = IWANTE_NEAR_PLAYER_WAIT_FRAMES;
                        if (vec3_horz_dist(&m_pos, &v) < FX32_CONST(1024)) {
                            if (v.x < m_pos.x)
                                m_prev_angle.y = -DEG(90);
                            else
                                m_prev_angle.y = DEG(90);
                            m_horz_accel_step = 0;
                            m_horz_speed = 0;
                            m_sub_state = P7_STEP_SIDEWAYS_RUN;
                        }
                    }
                }
            }
            break;
        case P7_STEP_SIDEWAYS_RUN:
            if (m_horz_accel_step < IWANTE_HORZ_ACCEL_STEP_MAX) {
                if (m_timer1 != 0)
                    m_horz_accel_step += IWANTE_ACCEL_STEP_SLOW;
                else
                    m_horz_accel_step += IWANTE_ACCEL_STEP_FAST;
            }
            approach_linear(m_horz_speed, FX32_CONST(600), m_horz_accel_step);
            if (clamp_to_arena() == 1) {
                m_horz_speed = 0;
                m_prev_angle.y = 0;
                m_sub_state = P7_STEP_RETURN;
            }
            break;
        case P7_STEP_WAIT_HITTABLE:
            begin_vulnerable();
            if ((unsigned short)(m_blend_anm_model.curr_frame >> 0xc) == 0)
                play_bank3_sound_at_position(SE_ANIM_FRAME_0, &m_cam_space_pos);
            if (m_state_work1 == 1) {
                int r = check_attacked();
                update_texture_pattern();
                if (r != 0) {
                    if (r == 1)
                        m_sub_state = P7_STEP_HIT;
                    break;
                }
            }
            if (s_completion_count != 0) {
                end_vulnerable();
                m_sub_state = P7_STEP_RESTORE;
            }
            break;
        case P7_STEP_HIT:
            if (m_blend_anm_model.finished() != 0) {
                end_vulnerable();
                m_sub_state = P7_STEP_RESTORE;
            }
            break;
        case P7_STEP_RESTORE:
            if (m_blend_anm_model.finished() != 0) {
                set_rest_hit_volume();
                if (m_mesh_collider2.is_enabled() != 0)
                    m_mesh_collider2.disable();
                if (m_part_idx == PART_HAND_1)
                    m_mesh_collider2.set_file(
                            (KCLFile*)(g_iwante_move_r_collision_file.file_ptr),
                            m_clsn_mat2,
                            IWANTE_CLSN_SCALE,
                            m_angle.y,
                            s_iwante_clps2
                    );
                else
                    m_mesh_collider2.set_file(
                            (KCLFile*)(g_iwante_move_l_collision_file.file_ptr),
                            m_clsn_mat2,
                            IWANTE_CLSN_SCALE,
                            m_angle.y,
                            s_iwante_clps3
                    );
                m_mesh_collider2.set_before_clsn_callback(&dBgW::update_pos_with_transform);
                m_mesh_collider2.set_stood_on_callback(&on_stood_upon);
                m_mesh_collider2.set_filter_by_move_dir();
                m_mesh_collider2.enable_for(this);
                s_completion_count += 1;
                m_sub_state = P7_STEP_WAIT_PHASE_END;
            }
            break;
        case P7_STEP_RETURN:
            if (m_timer1 == 0) {
                vec3_approach_horz(&m_pos, &m_rest_pos, FX32_CONST(40));
                if (vec3_horz_dist(&m_pos, &m_rest_pos) <= FX32_CONST(40)) {
                    s_hands_ready ^= m_part_idx;
                    m_pos.x = m_rest_pos.x;
                    m_pos.y = m_rest_pos.y;
                    m_pos.z = m_rest_pos.z;
                    s_completion_count += 1;
                    if (s_hands_alive != HANDS_BOTH)
                        s_completion_count += 1;
                    m_sub_state = P7_STEP_WAIT_PHASE_END;
                }
            }
            break;
        case P7_STEP_WAIT_PHASE_END:
            if (s_fight_phase != ATTACK_PATTERN_7) {
                m_flags = 0;
                set_state(&s_hand_waiting_state);
            }
            break;
    }
    return 1;
}

int daIwante_c::hand_pattern7_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    m_sub_state = P7_STEP_PICK_TARGET;
    return 1;
}

int daIwante_c::hand_pattern6_execute()
{
    FxVec3 v;

    switch (m_sub_state) {
        case P6_STEP_PICK_TARGET:
            if (s_hands_ready == m_part_idx) {
                daPly_c* p = closest_player();
                if (p != 0) {
                    FxVec3* pp = &p->m_pos;
                    m_target_pos.x = pp->x;
                    m_target_pos.y = pp->y;
                    m_target_pos.z = pp->z;
                    m_target_pos.z -= FX32_CONST(200);
                    if (m_target_pos.z < -FX32_CONST(3154))
                        m_target_pos.z = -FX32_CONST(3154);
                    else if (m_target_pos.z > -FX32_CONST(1850))
                        m_target_pos.z = -FX32_CONST(1850);
                }
                if (m_target_pos.z > -FX32_CONST(2664)) {
                    if (m_target_pos.x < 0) {
                        if (m_part_idx == PART_HAND_1)
                            m_target_pos.x += FX32_CONST(450);
                        else
                            m_target_pos.x += FX32_CONST(300);
                    } else {
                        if (m_part_idx == PART_HAND_1)
                            m_target_pos.x -= FX32_CONST(300);
                        else
                            m_target_pos.x -= FX32_CONST(450);
                    }
                }
                play_bank3_sound_at_position(SE_START_MOVING, &m_cam_space_pos);
                m_sub_state = P6_STEP_WALK;
            } else if (m_timer1 == 0) {
                set_lowered_pose();
                m_sub_state = P6_STEP_WAIT_HITTABLE;
            }
            break;
        case P6_STEP_WALK:
            vec3_approach_horz(&m_pos, &m_target_pos, FX32_CONST(40));
            if (vec3_horz_dist(&m_pos, &m_target_pos) <= FX32_CONST(40)) {
                m_sub_state = P6_STEP_RETURN;
                if (get_player_depth_band() == 0) {
                    daPly_c* p = closest_player();
                    if (p != 0) {
                        FxVec3* pp = &p->m_pos;
                        v.x = pp->x;
                        v.y = pp->y;
                        v.z = pp->z;
                        m_timer1 = IWANTE_HAND_PATTERN6_EXECUTE_TIMER1_FRAMES;
                        if (vec3_horz_dist(&m_pos, &v) < FX32_CONST(1024)) {
                            if (v.x < m_pos.x)
                                m_prev_angle.y = -DEG(90);
                            else
                                m_prev_angle.y = DEG(90);
                            m_horz_accel_step = 0;
                            m_horz_speed = 0;
                            m_sub_state = P6_STEP_SIDEWAYS_RUN;
                        }
                    }
                }
            }
            break;
        case P6_STEP_SIDEWAYS_RUN:
            if (m_horz_accel_step < IWANTE_HORZ_ACCEL_STEP_MAX) {
                if (m_timer1 != 0)
                    m_horz_accel_step += IWANTE_ACCEL_STEP_SLOW;
                else
                    m_horz_accel_step += IWANTE_ACCEL_STEP_FAST;
            }
            approach_linear(m_horz_speed, FX32_CONST(600), m_horz_accel_step);
            if (clamp_to_arena() == 1) {
                m_horz_speed = 0;
                m_prev_angle.y = 0;
                m_sub_state = P6_STEP_RETURN;
            }
            break;
        case P6_STEP_WAIT_HITTABLE:
            begin_vulnerable();
            if ((unsigned short)(m_blend_anm_model.curr_frame >> 0xc) == 0)
                play_bank3_sound_at_position(SE_ANIM_FRAME_0, &m_cam_space_pos);
            if (m_state_work1 == 1) {
                int r = check_attacked();
                update_texture_pattern();
                if (r != 0) {
                    if (r == 1)
                        m_sub_state = P6_STEP_HIT;
                    break;
                }
            }
            if (s_completion_count != 0) {
                end_vulnerable();
                m_sub_state = P6_STEP_RESTORE;
            }
            break;
        case P6_STEP_HIT:
            if (m_blend_anm_model.finished() != 0) {
                end_vulnerable();
                m_sub_state = P6_STEP_RESTORE;
            }
            break;
        case P6_STEP_RESTORE:
            if (m_blend_anm_model.finished() != 0) {
                set_rest_hit_volume();
                if (m_mesh_collider2.is_enabled() != 0)
                    m_mesh_collider2.disable();
                if (m_part_idx == PART_HAND_1)
                    m_mesh_collider2.set_file(
                            (KCLFile*)(g_iwante_move_r_collision_file.file_ptr),
                            m_clsn_mat2,
                            IWANTE_CLSN_SCALE,
                            m_angle.y,
                            s_iwante_clps2
                    );
                else
                    m_mesh_collider2.set_file(
                            (KCLFile*)(g_iwante_move_l_collision_file.file_ptr),
                            m_clsn_mat2,
                            IWANTE_CLSN_SCALE,
                            m_angle.y,
                            s_iwante_clps3
                    );
                m_mesh_collider2.set_before_clsn_callback(&dBgW::update_pos_with_transform);
                m_mesh_collider2.set_stood_on_callback(&on_stood_upon);
                m_mesh_collider2.set_filter_by_move_dir();
                m_mesh_collider2.enable_for(this);
                s_completion_count += 1;
                m_sub_state = P6_STEP_WAIT_PHASE_END;
            }
            break;
        case P6_STEP_RETURN:
            vec3_approach_horz(&m_pos, &m_rest_pos, FX32_CONST(40));
            if (vec3_horz_dist(&m_pos, &m_rest_pos) <= FX32_CONST(40)) {
                s_hands_ready ^= m_part_idx;
                m_pos.x = m_rest_pos.x;
                m_pos.y = m_rest_pos.y;
                m_pos.z = m_rest_pos.z;
                s_completion_count += 1;
                if (s_hands_alive != HANDS_BOTH)
                    s_completion_count += 1;
                m_sub_state = P6_STEP_WAIT_PHASE_END;
            }
            break;
        case P6_STEP_WAIT_PHASE_END:
            if (s_fight_phase != ATTACK_PATTERN_6)
                set_state(&s_hand_waiting_state);
            break;
    }
    return 1;
}

int daIwante_c::hand_pattern6_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    m_sub_state = P6_STEP_PICK_TARGET;
    return 1;
}

int daIwante_c::hand_pattern5_execute()
{
    switch (m_sub_state) {
        case P5_STEP_HOP:
            if (m_timer1 != 0)
                break;
            if (s_hands_ready == m_part_idx) {
                m_vert_accel = -FX32_CONST(10);
                m_speed.y = FX32_CONST(100);
                m_flags = IWANTE_FLAGS_STEP;
                m_sub_state = P5_STEP_LAND;
            } else {
                set_lowered_pose();
                m_sub_state = P5_STEP_WAIT_HITTABLE;
            }
            break;

        case P5_STEP_LAND:
            if (m_vert_accel == 0)
                break;
            if (m_rest_pos.y < m_pos.y)
                break;
            m_pos.y = m_rest_pos.y;
            m_speed.y = 0;
            m_vert_accel = 0;
            pound_ground(FX32_CONST(2000));
            s_completion_count += 1;
            if (s_hands_alive != HANDS_BOTH)
                s_completion_count += 1;
            m_sub_state = P5_STEP_WAIT_PHASE_END;
            break;

        case P5_STEP_WAIT_HITTABLE:
            if (m_state_work1 == 1) {
                if (s_completion_count != 0) {
                    if (m_state_work0 > IWANTE_HITTABLE_WAIT_FRAMES) {
                        m_state_work0 = 0;
                        end_vulnerable();
                        m_sub_state = P5_STEP_RESTORE;
                        break;
                    }
                    m_state_work0 += 1;
                }
            }

            if ((unsigned short)(m_blend_anm_model.curr_frame >> 0xc) == 0) {
                play_bank3_sound_at_position(SE_ANIM_FRAME_0, &m_cam_space_pos);
            }

            begin_vulnerable();

            if (m_state_work1 != 1)
                break;

            update_texture_pattern();
            {
                int r = check_attacked();
                if (r == 0)
                    break;
                if (r == 1) {
                    m_sub_state = P5_STEP_HIT;
                }
            }
            break;

        case P5_STEP_HIT:
            if (m_blend_anm_model.finished() == 0)
                break;
            end_vulnerable();
            m_sub_state = P5_STEP_RESTORE;
            break;

        case P5_STEP_RESTORE:
            if (m_blend_anm_model.finished() == 0)
                break;
            set_rest_hit_volume();
            if (m_mesh_collider2.is_enabled() != 0)
                m_mesh_collider2.disable();

            if (m_part_idx == PART_HAND_1) {
                m_mesh_collider2.set_file(
                        (KCLFile*)(g_iwante_move_r_collision_file.file_ptr),
                        m_clsn_mat2,
                        IWANTE_CLSN_SCALE,
                        m_angle.y,
                        s_iwante_clps2
                );
            } else {
                m_mesh_collider2.set_file(
                        (KCLFile*)(g_iwante_move_l_collision_file.file_ptr),
                        m_clsn_mat2,
                        IWANTE_CLSN_SCALE,
                        m_angle.y,
                        s_iwante_clps3
                );
            }

            m_mesh_collider2.set_before_clsn_callback(&dBgW::update_pos_with_transform);
            m_mesh_collider2.set_stood_on_callback(&on_stood_upon);
            m_mesh_collider2.set_filter_by_move_dir();
            m_mesh_collider2.enable_for(this);

            s_completion_count += 1;
            m_sub_state = P5_STEP_WAIT_PHASE_END;
            break;

        case P5_STEP_WAIT_PHASE_END:
            if (s_fight_phase == ATTACK_PATTERN_5)
                break;
            m_flags = 0;
            set_state(&s_hand_waiting_state);
            break;
    }

    return 1;
}

int daIwante_c::hand_pattern5_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    m_sub_state = P5_STEP_HOP;
    return 1;
}

int daIwante_c::hand_pattern4_execute()
{
    if (follow_phase() != 0 && follow_phase() != ATTACK_PATTERN_4) {
        m_flags = 0;
        set_rest_hit_volume();
        return 1;
    }
    set_pound_hit_volume();
    switch (m_sub_state) {
        case P4_STEP_HOP:
            if (s_hands_ready == m_part_idx) {
                m_vert_accel = -FX32_CONST(20);
                m_speed.y = FX32_CONST(100);
                m_sub_state++;
            }
            break;
        case P4_STEP_LAND:
            if (m_vert_accel != 0) {
                if (m_rest_pos.y >= m_pos.y) {
                    m_pos.y = m_rest_pos.y;
                    m_speed.y = 0;
                    m_vert_accel = 0;
                    pound_ground(FX32_CONST(2000));
                    if ((s_hands_ready & m_part_idx) != 0)
                        s_hands_ready ^= m_part_idx;
                    m_sub_state = P4_STEP_HOP;
                }
            }
            break;
    }
    return 1;
}

int daIwante_c::hand_pattern4_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    m_sub_state = P4_STEP_HOP;
    return 1;
}

int daIwante_c::hand_waiting_execute()
{
    int r = follow_phase();
    if (r != 0) {
        s_hands_ready ^= m_part_idx;
        if (s_hands_alive != HANDS_BOTH) {
            s_hands_ready |= HANDS_BOTH;
        }
    }
    return 1;
}

int daIwante_c::hand_waiting_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    m_sub_state = 0;
    return 1;
}

int daIwante_c::hand_rise_execute()
{
    if (m_state_work0 == 0) {
        if (s_fight_phase == PHASE_RISE) {
            m_blend_anm_model.speed = FX32_ONE;
            if (m_part_idx == PART_HAND_1) {
                m_speed.y = FX32_CONST(45);
                m_vert_accel = -FX32_CONST(2);
            } else {
                m_speed.y = FX32_CONST(10);
                m_vert_accel = -FX32_CONST(0.5);
            }
            m_state_work0 = 1;
            play_bank3_sound_at_position(SE_START_MOVING, &m_cam_space_pos);
        }
        return 1;
    }

    vec3_approach_horz(&m_pos, &m_rest_pos, FX32_CONST(20));
    if (m_vert_accel != 0) {
        int v = m_rest_pos.y;
        if (v >= m_pos.y) {
            m_pos.y = v;
            m_speed.y = 0;
            m_vert_accel = 0;
            pound_ground(FX32_CONST(2000));
        }
    }

    if (m_vert_accel == 0 && vec3_horz_dist(&m_pos, &m_rest_pos) <= FX32_CONST(20)
        && m_blend_anm_model.finished()) {
        m_mesh_collider2.enable_for(this);
        s_hands_ready |= m_part_idx;
        set_state(&s_hand_waiting_state);
    }
    return 1;
}

int daIwante_c::hand_rise_enter()
{
    if (m_part_idx == PART_HAND_2) {
        m_blend_anm_model.set_anim(
                *(BCAFile*)g_iwante_wake_up_l_animation_file.file_ptr,
                IWANTE_BLEND_FRAMES,
                ANIM_PLAY_ONCE,
                FX32_ONE,
                0
        );
        m_texture_sequence.set_file(
                *(BTPFile*)g_iwante_close_l_texture_sequence_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
        );
    } else {
        m_blend_anm_model.set_anim(
                *(BCAFile*)g_iwante_wake_up_r_animation_file.file_ptr,
                IWANTE_BLEND_FRAMES,
                ANIM_PLAY_ONCE,
                FX32_ONE,
                0
        );
        m_texture_sequence.set_file(
                *(BTPFile*)g_iwante_close_r_texture_sequence_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
        );
    }
    m_blend_anm_model.speed = 0;
    m_state_work0 = 0;
    m_state_work1 = 0;
    return 1;
}

int daIwante_c::body_pattern_running_execute()
{
    if (s_hands_alive == 0) {
        m_timer2 = IWANTE_BODY_PATTERN_RUNNING_EXECUTE_TIMER2_FRAMES;
        set_state(&s_body_talk_state);
        return 1;
    }
    if (s_completion_count >= IWANTE_NUM_HANDS) {
        s_fight_phase = PHASE_REST;
        set_state(&s_body_decision_state);
    }
    return 1;
}

int daIwante_c::body_pattern_running_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    m_sub_state = 0;
    return 1;
}

s32 daIwante_c::body_pattern9_execute()
{
    s32 r = wait_for_hands_ready();
    if (r == 0) {
        return 1;
    }
    m_pick_count = 0;
    s_picked_hand_toggle = 0;
    set_state(&s_body_pattern_running_state);
    return 1;
}

int daIwante_c::body_pattern9_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    m_sub_state = 0;
    return 1;
}

int daIwante_c::body_pattern8_execute()
{
    if (wait_for_hands_ready() == 0)
        return 1;
    if ((((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x1f) & 1) == 0)
        s_hands_ready = PART_HAND_2;
    else
        s_hands_ready = PART_HAND_1;
    m_pick_count = 0;
    set_state(&s_body_pattern_running_state);
    return 1;
}

int daIwante_c::body_pattern8_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    m_sub_state = 0;
    return 1;
}

s32 daIwante_c::body_pattern7_execute()
{
    s32 r = wait_for_hands_ready();
    if (r == 0)
        return 1;
    if (s_hands_alive == HANDS_BOTH) {
        if (!(s_picked_hand_toggle & 1))
            s_hands_ready = PART_HAND_2;
        else
            s_hands_ready = PART_HAND_1;
    } else {
        s_hands_ready = s_hands_alive;
    }
    m_pick_count += 1;
    s_picked_hand_toggle += 1;
    s_picked_hand_toggle &= 1;
    set_state(&s_body_pattern_running_state);
    return 1;
}

int daIwante_c::body_pattern7_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    m_sub_state = 0;
    return 1;
}

s32 daIwante_c::body_pattern6_execute()
{
    s32 r = wait_for_hands_ready();
    if (r == 0)
        return 1;
    if (s_hands_alive == HANDS_BOTH) {
        if (!(s_picked_hand_toggle & 1))
            s_hands_ready = PART_HAND_2;
        else
            s_hands_ready = PART_HAND_1;
    } else {
        s_hands_ready = s_hands_alive;
    }
    m_pick_count += 1;
    s_picked_hand_toggle += 1;
    s_picked_hand_toggle &= 1;
    set_state(&s_body_pattern_running_state);
    return 1;
}

int daIwante_c::body_pattern6_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    m_sub_state = 0;
    return 1;
}

s32 daIwante_c::body_pattern5_execute()
{
    s32 r = wait_for_hands_ready();
    if (r == 0)
        return 1;
    if (s_hands_alive == HANDS_BOTH) {
        if (!(s_picked_hand_toggle & 1))
            s_hands_ready = PART_HAND_2;
        else
            s_hands_ready = PART_HAND_1;
    } else {
        s_hands_ready = s_hands_alive;
    }
    m_pick_count += 1;
    s_picked_hand_toggle += 1;
    s_picked_hand_toggle &= 1;
    set_state(&s_body_pattern_running_state);
    return 1;
}

int daIwante_c::body_pattern5_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = IWANTE_BODY_PATTERN5_ENTER_TIMER1_FRAMES;
    m_sub_state = 0;
    return 1;
}

int daIwante_c::body_pattern4_execute()
{
    if (wait_for_hands_ready() == 0)
        return 1;
    if (m_timer1 == 0) {
        if (get_player_depth_band() != -FX32_CONST(3154)) {
            if (s_hands_ready == 0) {
                s_fight_phase = PHASE_REST;
                m_timer2 = IWANTE_BODY_PATTERN4_EXECUTE_TIMER2_FRAMES;
                set_state(&s_body_decision_state);
            }
            return 1;
        }
    }
    if (s_hands_ready == 0) {
        if (s_hands_alive == HANDS_BOTH) {
            if (m_state_work0 == 0)
                s_hands_ready = PART_HAND_1;
            else
                s_hands_ready = PART_HAND_2;
        } else {
            s_hands_ready = s_hands_alive;
        }
        m_state_work0 += 1;
        m_state_work0 &= 1;
    }
    return 1;
}

int daIwante_c::body_pattern4_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = IWANTE_BODY_PATTERN4_ENTER_TIMER1_FRAMES;
    m_sub_state = 0;
    return 1;
}

int daIwante_c::body_decision_execute()
{
    daPly_c* p = closest_player();
    int coin_flip;
    int v;

    if (s_hands_alive == 0) {
        m_timer2 = IWANTE_BODY_DECISION_EXECUTE_TIMER2_FRAMES;
        set_state(&s_body_talk_state);
        return 1;
    }

    if (p == 0 || m_timer2 != 0)
        return 1;

    coin_flip = ((unsigned int)random_int_internal(&g_actor_rng.value) >> 31) & 1;

    s_completion_count = 0;
    s_hands_ready = 0;
    v = get_player_depth_band();
    if (v == -FX32_CONST(3154)) {
        s_fight_phase = ATTACK_PATTERN_4;
        set_state(&s_body_pattern4_state);
        return 1;
    }

    if (m_pick_count > s_special_pattern_threshold + IWANTE_SPECIAL_PATTERN_PICKS) {
        if (s_hands_alive == HANDS_BOTH) {
            s_special_pattern_threshold++;
            s_special_pattern_threshold &= 1;
            s_fight_phase = ATTACK_PATTERN_8;
            set_state(&s_body_pattern8_state);
        } else {
            s_special_pattern_threshold = -IWANTE_SPECIAL_PATTERN_PICKS;
            s_fight_phase = ATTACK_PATTERN_9;
            set_state(&s_body_pattern9_state);
        }
        return 1;
    }

    v = get_player_depth_band();
    if (v == -FX32_CONST(2896)) {
        s_fight_phase = ATTACK_PATTERN_5;
        set_state(&s_body_pattern5_state);
        return 1;
    }

    if (coin_flip == 0) {
        s_fight_phase = ATTACK_PATTERN_7;
        set_state(&s_body_pattern7_state);
    } else {
        s_fight_phase = ATTACK_PATTERN_6;
        set_state(&s_body_pattern6_state);
    }
    return 1;
}

int daIwante_c::body_decision_enter()
{
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    m_sub_state = 0;
    return 1;
}

int daIwante_c::body_talk_execute()
{
    struct FxVec3 v1, v2, input, output, star;
    dCamera_c* cam;
    int msgid;

    if (m_timer2)
        return 1;

    cam = g_camera;
    if (m_sub_state == 0) {
        cam->hold_for_script();
        m_talk_player = closest_player();
        if (m_talk_player != 0)
            m_talk_player->set_no_control_state(PLAYER_NOCTRL_WATCH_EVENT, -1, 0);
        m_sub_state = 1;
    } else {
        v1.x = m_pos.x;
        v1.y = m_pos.y;
        v1.z = m_pos.z;
        v2.x = m_pos.x;
        v2.y = m_pos.y;
        v2.z = m_pos.z;
        v1.y += FX32_CONST(256);
        v2.x += FX32_CONST(16);
        v2.y += FX32_CONST(256);
        v2.z += FX32_CONST(1380);
        camera_ease_out_toward(cam, &cam->lookAt, &v1);
        camera_ease_out_toward(cam, &cam->pos, &v2);
    }

    if (s_hands_alive == HANDS_BOTH) {
        if (s_hands_ready != HANDS_BOTH)
            return 1;
    }

    if (m_state_work1 == 0) {
        if (m_talk_player != 0) {
            input.x = 0;
            input.y = 0;
            input.z = 0;
            output.x = 0;
            output.y = 0;
            output.z = 0;
            input.y = FX32_CONST(50);
            input.z = -FX32_CONST(50);

            matrix4_x3_from_rotation_y(&g_scratch_mtx, 0);
            MTX_MultVec43(&input, &g_scratch_mtx, &output);

            output.x += m_pos.x;
            output.y += m_pos.y;
            output.z += m_pos.z;

            msgid = MSG_BEFORE_FIGHT;
            if (s_hands_alive == 0) {
                msgid = MSG_AFTER_FIGHT;
                Audio::change_music_volume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
            }

            m_talk_player->m_state_flags |= PLAYER_SF_RELEASE_NO_CONTROL;
            DialogMessage::prepare_talk();
            if (m_talk_player->show_message(*this, msgid, &output, 0, 0) == 1) {
                m_state_work1 = 1;
                play_bank3_sound_at_position(SE_TALK_STARTED, &m_cam_space_pos);
            }
        }
    } else {
        if (m_talk_player != 0) {
            if (m_talk_player->get_talk_state() < 0) {
                cam->m_flags &= ~CAMERA_FLAG_SCRIPT_HOLD;
                DialogMessage::end_talk();
                if (s_hands_alive == HANDS_BOTH) {
                    Audio::load_and_set_music_layer3(NCS_BGM_BOSS);
                    sound_set_range4();
                    set_state(&s_body_decision_state);
                } else {
                    Audio::change_music_volume(SOUND_VOLUME_MAX, FX32_CONST(21.4));
                    Audio::stop_loaded_music_layer3();
                    sound_set_range0();
                    star.x = 0;
                    star.y = -FX32_CONST(1500);
                    star.z = -FX32_CONST(3660);
                    untrack_and_spawn_star(m_star_tracked, mStarId, star, IWANTE_STAR_SPAWN_HOW);
                    mark_for_destruction();
                }
            }
        }
    }
    return 1;
}

int daIwante_c::body_talk_enter()
{
    if (m_mesh_collider2.is_enabled() != 0) {
        m_mesh_collider2.disable();
    }
    m_state_work0 = 0;
    m_state_work1 = 0;
    m_timer1 = 0;
    m_sub_state = 0;
    return 1;
}

int daIwante_c::body_dormant_execute()
{
    daPly_c* p = closest_player();
    if (p != 0) {
        const FxVec3* pos = &p->m_pos;
        FxVec3 player_pos = *pos;
        if (player_pos.y < -FX32_CONST(768)) {
            if (!is_off_screen(this) && player_pos.z < -FX32_CONST(3440))
                s_completion_count += 1;
        }
    }
    if (s_completion_count > IWANTE_NUM_HANDS) {
        s_completion_count = 0;
        s_fight_phase = PHASE_RISE;
        set_state(&s_body_talk_state);
    }
    return 1;
}

int daIwante_c::body_dormant_enter()
{
    return 1;
}

int daIwante_c::set_state(void* pv)
{
    m_state = (EyerokState*)pv;
    if (m_state->enter == 0)
        return 1;
    return (this->*m_state->enter)();
}

void daIwante_c::update_collision_matrix()
{
    matrix4_x3_from_rotation_y(&m_clsn_mat2, m_angle.y);
    m_clsn_mat2.t.x = m_pos.x;
    m_clsn_mat2.t.y = m_pos.y;
    m_clsn_mat2.t.z = m_pos.z;
    m_mesh_collider2.transform(m_clsn_mat2, m_angle.y);
}

void daIwante_c::update_model_matrices()
{
    FxVec3 v;
    vec3_asr(&v, &m_pos, IWANTE_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    if (m_part_idx == PART_MAIN)
        m_model2.mat4x3 = g_scratch_mtx;
    else
        m_blend_anm_model.mat4x3 = g_scratch_mtx;
    if (m_part_idx == PART_MAIN)
        return;
    if (m_rest_pos.y >= m_pos.y)
        return;
    {
        int d;
        if (m_part_idx == PART_HAND_2)
            d = FX32_CONST(100);
        else
            d = -FX32_CONST(100);
        matrix4_x3_from_translation(
                &g_scratch_mtx,
                (m_pos.x + d) >> 3,
                (m_pos.y - FX32_CONST(8)) >> 3,
                (m_pos.z + FX32_CONST(160)) >> 3
        );
    }
    m_shadow_mtx = g_scratch_mtx;
    drop_shadow_rad_height(
            m_shadow_model, m_shadow_mtx, FX32_CONST(320), FX32_CONST(600), IWANTE_SHADOW_ALPHA
    );
}

int daIwante_c::cleanup_resources()
{
    if (m_mesh_collider2.is_enabled())
        m_mesh_collider2.disable();
    if (m_part_idx == PART_MAIN) {
        g_iwante_dummy_model_file.release();
        g_iwante_rhand_model_file.release();
        g_iwante_lhand_model_file.release();
        g_iwante_close_r_texture_sequence_file.release();
        g_iwante_open_r_texture_sequence_file.release();
        g_iwante_close_l_texture_sequence_file.release();
        g_iwante_open_l_texture_sequence_file.release();
        g_iwante_damage_l_animation_file.release();
        g_iwante_damage_r_animation_file.release();
        g_iwante_dead_l_animation_file.release();
        g_iwante_dead_r_animation_file.release();
        g_iwante_wait_end_l_animation_file.release();
        g_iwante_wait_end_r_animation_file.release();
        g_iwante_wait_l_animation_file.release();
        g_iwante_wait_r_animation_file.release();
        g_iwante_wake_up_l_animation_file.release();
        g_iwante_wake_up_r_animation_file.release();
        g_iwante_collision_file.release();
        g_iwante_move_l_collision_file.release();
        g_iwante_move_r_collision_file.release();
        g_iwante_wait_l_collision_file.release();
        g_iwante_wait_r_collision_file.release();
    }
    return 1;
}

void daIwante_c::on_pending_destroy()
{ }

int daIwante_c::render()
{
    if (m_part_idx == PART_MAIN) {
        if (s_fight_phase == PHASE_DORMANT) {
            m_model2.render(0);
        }
        return 1;
    }
    if (s_fight_phase == PHASE_DORMANT)
        return 1;
    m_texture_sequence.dExtAnmTexPat_c::refresh_frame(m_blend_anm_model.data);
    m_blend_anm_model.render(0);
    return 1;
}

static inline u32 new_dust(u32 handle, u32 id, const FxVec3& pos)
{
    return ParticleFx::EffectSystem::New(handle, id, pos.x, pos.y, pos.z, 0, 0);
}

int daIwante_c::behavior()
{
    dec_if_above0_short(&m_timer1);
    dec_if_above0_short(&m_timer2);

    if (m_state->m_run)
        (this->*m_state->m_run)();

    if (m_dust_counter != 0) {
        if ((m_dust_counter & 1) == 0) {
            int rnd = random_int_internal(&g_actor_rng.value);
            int idx = m_dust_counter >> 1;
            FxVec3 vec_in;
            FxVec3 vec_out;
            m_dust_pos[idx].x = m_pos.x;
            m_dust_pos[idx].y = m_pos.y;
            m_dust_pos[idx].z = m_pos.z;
            vec_in.x = 0;
            vec_in.y = 0;
            vec_in.z = 0;
            vec_out.x = 0;
            vec_out.y = 0;
            vec_out.z = 0;
            if (m_state != &s_hand_defeat_state) {
                if (m_angle.y != 0) {
                    vec_in.z = (IWANTE_DUST_Z_CENTER - (((rnd >> 8) & IWANTE_DUST_Z_RAND_MASK) << 2)) << 12;
                    matrix4_x3_from_rotation_y(&g_scratch_mtx, (s16)(m_angle.y - DEG(90)));
                    MTX_MultVec43(&vec_in, &g_scratch_mtx, &vec_out);
                    m_dust_pos[idx].x += vec_out.x;
                    m_dust_pos[idx].z += vec_out.z;
                } else {
                    if (((rnd >> 16) & 1) == 0)
                        m_dust_pos[idx].x
                                += (((rnd >> 8) & IWANTE_DUST_SIDE_RAND_MASK) * IWANTE_DUST_SIDE_STEP) << 12;
                    else
                        m_dust_pos[idx].x
                                -= (((rnd >> 8) & IWANTE_DUST_SIDE_RAND_MASK) * IWANTE_DUST_SIDE_STEP) << 12;
                    m_dust_pos[idx].z += FX32_CONST(25);
                }
                m_dust_pos[idx].y += ((m_dust_counter * IWANTE_DUST_RISE_PER_PUFF) + IWANTE_DUST_BASE_HEIGHT)
                        << 12;
            } else {
                if (m_angle.y != 0) {
                    vec_in.z = (IWANTE_DUST_Z_CENTER - (((rnd >> 8) & IWANTE_DUST_Z_RAND_MASK) << 2)) << 12;
                    matrix4_x3_from_rotation_y(&g_scratch_mtx, (s16)(m_angle.y - DEG(90)));
                    MTX_MultVec43(&vec_in, &g_scratch_mtx, &vec_out);
                    m_dust_pos[idx].x += vec_out.x;
                    m_dust_pos[idx].z += vec_out.z;
                } else {
                    int a = ((rnd >> 24) & IWANTE_DEATH_DUST_RAND_MASK) * IWANTE_DEATH_DUST_STEP;
                    int b = ((rnd >> 16) & IWANTE_DEATH_DUST_RAND_MASK) * IWANTE_DEATH_DUST_STEP;
                    m_dust_pos[idx].z -= FX32_CONST(100);
                    m_dust_pos[idx].x += (IWANTE_DEATH_DUST_CENTER - a) << 12;
                    m_dust_pos[idx].z += (IWANTE_DEATH_DUST_CENTER - b) << 12;
                }
                m_dust_pos[idx].y += FX32_CONST(150);
            }
        }

        for (int i = 0; i < IWANTE_NUM_DUST_PUFFS; i++) {
            if (m_dust_pos[i].x != 0 || m_dust_pos[i].y != 0 || m_dust_pos[i].z != 0) {
                m_dust_particle1[i] = new_dust(m_dust_particle1[i], IWANTE_DUST_PARTICLE_A, m_dust_pos[i]);
                m_dust_particle2[i] = new_dust(m_dust_particle2[i], IWANTE_DUST_PARTICLE_B, m_dust_pos[i]);
            }
        }

        m_dust_counter++;
        if (m_dust_counter > IWANTE_DUST_CYCLE_FRAMES) {
            m_dust_counter = 0;
            for (int j = 0; j < IWANTE_NUM_DUST_PUFFS; j++) {
                m_dust_pos[j].x = 0;
                m_dust_pos[j].y = 0;
                m_dust_pos[j].z = 0;
            }
        }
    }

    if (m_part_idx == PART_MAIN) {
        update_model_matrices();
        if (m_mesh_collider2.is_enabled() != 0)
            update_collision_matrix();
        return 1;
    }

    {
        m_rest_pos.y = m_spawn_pos.y + FX32_CONST(8);
        update_pos(0);
        md_cc_ac_pos_c.pos.x = m_pos.x;
        md_cc_ac_pos_c.pos.y = m_pos.y;
        md_cc_ac_pos_c.pos.z = m_pos.z;
        FxVec3 vrel(s_hand_hit_volume_offset[0], s_hand_hit_volume_offset[1], s_hand_hit_volume_offset[2]);
        md_cc_ac_pos_c.set_pos_relative_to_actor(vrel);
        update_model_matrices();
        if (m_mesh_collider2.is_enabled() != 0)
            update_collision_matrix();
        md_cc_ac_pos_c.clear();
        md_cc_ac_pos_c.dCc_c::refresh_frame();
        m_blend_anm_model.advance();
        m_texture_sequence.advance();
    }
    return 1;
}

int daIwante_c::init_resources()
{
    FxVec3 v;
    FxVec3 w;

    m_part_idx = create_param & IWANTE_PART_IDX_PARAM_MASK;
    if (m_part_idx == IWANTE_PART_IDX_UNSET)
        m_part_idx = 0;
    mStarId = (create_param >> IWANTE_STAR_ID_PARAM_SHIFT) & IWANTE_STAR_ID_PARAM_MASK;
    m_star_tracked = track_star(mStarId, IWANTE_STAR_MARKER_TYPE);
    if (m_part_idx > PART_HAND_2)
        m_part_idx = 0;

    switch (m_part_idx) {
        case 0:
            m_model2.set_file(dExtSimpleModel_c::load_file(g_iwante_dummy_model_file), 1, -1);
            dExtSimpleModel_c::load_file(g_iwante_rhand_model_file);
            dExtSimpleModel_c::load_file(g_iwante_lhand_model_file);
            dExtAnmTexPat_c::load_file(g_iwante_close_r_texture_sequence_file);
            dExtAnmTexPat_c::load_file(g_iwante_open_r_texture_sequence_file);
            dExtAnmTexPat_c::load_file(g_iwante_close_l_texture_sequence_file);
            dExtAnmTexPat_c::load_file(g_iwante_open_l_texture_sequence_file);
            dExtFrameCtrl_c::load_file(g_iwante_damage_l_animation_file);
            dExtFrameCtrl_c::load_file(g_iwante_damage_r_animation_file);
            dExtFrameCtrl_c::load_file(g_iwante_dead_l_animation_file);
            dExtFrameCtrl_c::load_file(g_iwante_dead_r_animation_file);
            dExtFrameCtrl_c::load_file(g_iwante_wait_end_l_animation_file);
            dExtFrameCtrl_c::load_file(g_iwante_wait_end_r_animation_file);
            dExtFrameCtrl_c::load_file(g_iwante_wait_l_animation_file);
            dExtFrameCtrl_c::load_file(g_iwante_wait_r_animation_file);
            dExtFrameCtrl_c::load_file(g_iwante_wake_up_l_animation_file);
            dExtFrameCtrl_c::load_file(g_iwante_wake_up_r_animation_file);
            dBgW_Kc::load_file(g_iwante_collision_file);
            dBgW_Kc::load_file(g_iwante_move_l_collision_file);
            dBgW_Kc::load_file(g_iwante_move_r_collision_file);
            dBgW_Kc::load_file(g_iwante_wait_l_collision_file);
            dBgW_Kc::load_file(g_iwante_wait_r_collision_file);
            break;
        case 1:
            if (m_blend_anm_model.set_file((BMDFile*)g_iwante_rhand_model_file.file_ptr, 1, -1) == 0)
                return 0;
            dExtAnmTexPat_c::prepare(
                    *(BMDFile*)g_iwante_rhand_model_file.file_ptr,
                    *(BTPFile*)g_iwante_close_r_texture_sequence_file.file_ptr
            );
            dExtAnmTexPat_c::prepare(
                    *(BMDFile*)g_iwante_rhand_model_file.file_ptr,
                    *(BTPFile*)g_iwante_open_r_texture_sequence_file.file_ptr
            );
            break;
        case PART_HAND_2:
            if (m_blend_anm_model.set_file((BMDFile*)g_iwante_lhand_model_file.file_ptr, 1, -1) == 0)
                return 0;
            dExtAnmTexPat_c::prepare(
                    *(BMDFile*)g_iwante_lhand_model_file.file_ptr,
                    *(BTPFile*)g_iwante_close_l_texture_sequence_file.file_ptr
            );
            dExtAnmTexPat_c::prepare(
                    *(BMDFile*)g_iwante_lhand_model_file.file_ptr,
                    *(BTPFile*)g_iwante_open_l_texture_sequence_file.file_ptr
            );
            break;
    }

    if (m_part_idx != PART_MAIN) {
        m_shadow_model.init_cylinder();
        w.x = s_hand_hit_volume_offset[0];
        w.y = s_hand_hit_volume_offset[1];
        w.z = s_hand_hit_volume_offset[2];
        md_cc_ac_pos_c.init(this, w, FX32_CONST(100), FX32_CONST(100), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    }

    for (int i = 0; i < IWANTE_NUM_DUST_PUFFS; i++) {
        m_dust_pos[i].x = 0;
        m_dust_pos[i].y = 0;
        m_dust_pos[i].z = 0;
    }

    m_terminal_velocity = -FX32_CONST(100);
    m_hand_unique_id1 = 0;
    m_hand_unique_id2 = 0;

    if (m_part_idx == PART_MAIN) {
        dActor_c* r;
        m_pos.z -= FX32_CONST(124);
        m_rest_pos.x = m_pos.x;
        m_rest_pos.y = m_pos.y;
        m_rest_pos.z = m_pos.z;
        v.x = m_pos.x;
        v.y = m_pos.y;
        v.z = m_pos.z;
        v.x += FX32_CONST(403);
        r = dActor_c::spawn(ACTOR_IWANTE, 1, v, 0, m_area_id, -1);
        if (r != 0)
            m_hand_unique_id1 = r->unique_id;
        v.x = m_pos.x;
        v.x -= FX32_CONST(396);
        r = dActor_c::spawn(ACTOR_IWANTE, PART_HAND_2, v, 0, m_area_id, -1);
        if (r != 0)
            m_hand_unique_id2 = r->unique_id;
        s_picked_hand_toggle = 0;
        s_completion_count = 0;
        s_hands_ready = 0;
        s_special_pattern_threshold = 1;
        s_fight_phase = PHASE_DORMANT;
        s_hands_alive = HANDS_BOTH;
        m_mesh_collider2.set_file(
                (KCLFile*)(g_iwante_collision_file.file_ptr),
                m_clsn_mat2,
                IWANTE_CLSN_SCALE,
                m_angle.y,
                s_iwante_clps4
        );
        m_mesh_collider2.set_before_clsn_callback(&dBgW::update_pos_with_transform);
        m_mesh_collider2.set_stood_on_callback(&on_stood_upon);
        m_mesh_collider2.enable_for(this);
        m_timer2 = IWANTE_INIT_RESOURCES_TIMER2_FRAMES;
        set_state(&s_body_dormant_state);
    } else {
        m_rest_pos.x = m_pos.x;
        m_rest_pos.y = m_pos.y;
        m_rest_pos.z = m_pos.z;
        m_spawn_pos.x = m_pos.x;
        m_spawn_pos.y = m_pos.y;
        m_spawn_pos.z = m_pos.z;
        if (m_part_idx == PART_HAND_1) {
            m_mesh_collider2.set_file(
                    (KCLFile*)(g_iwante_move_r_collision_file.file_ptr),
                    m_clsn_mat2,
                    IWANTE_CLSN_SCALE,
                    m_angle.y,
                    s_iwante_clps2
            );
            m_rest_pos.x -= FX32_CONST(799);
        } else {
            m_mesh_collider2.set_file(
                    (KCLFile*)(g_iwante_move_l_collision_file.file_ptr),
                    m_clsn_mat2,
                    IWANTE_CLSN_SCALE,
                    m_angle.y,
                    s_iwante_clps3
            );
            m_rest_pos.x += FX32_CONST(799);
        }
        m_mesh_collider2.set_before_clsn_callback(&dBgW::update_pos_with_transform);
        m_mesh_collider2.set_stood_on_callback(&on_stood_upon);
        m_mesh_collider2.set_filter_by_move_dir();
        m_rest_pos.z -= FX32_CONST(50);
        m_hit_points = IWANTE_HAND_HIT_POINTS;
        s_pattern8_hands = 0;
        set_state(&s_hand_rise_state);
    }
    return 1;
}

int daIwante_c::on_aimed_at_with_egg()
{
    return FX32_CONST(40);
}

extern unsigned char s_completion_count;

void daIwante_c::on_stood_on(dActor_c* other)
{
    if (s_fight_phase != PHASE_DORMANT)
        return;
    if (other == 0)
        return;
    daPly_c* player = closest_player();
    if (player == 0)
        return;
    FxVec3 player_pos = player->m_pos;
    if (player_pos.z < -FX32_CONST(3193))
        s_completion_count++;
}

#pragma long_calls on
void daIwante_c::on_stood_upon(dBgW* collider, dActor_c* owner, dActor_c* other)
{
    static_cast<daIwante_c*>(owner)->on_stood_on(other);
}
#pragma long_calls off

daIwante_c* da_iwante_c_class_init(void)
{
    return new daIwante_c();
}

extern eyerok_pmf s_hand_pattern4_execute_pmf;
extern eyerok_pmf s_hand_waiting_execute_pmf;
extern eyerok_pmf s_body_pattern_running_execute_pmf;
extern eyerok_pmf s_hand_pattern9_execute_pmf;
extern eyerok_pmf s_hand_rise_execute_pmf;
extern eyerok_pmf s_hand_defeat_enter_pmf;
extern eyerok_pmf s_hand_pattern8_execute_pmf;
extern eyerok_pmf s_hand_pattern8_enter_pmf;
extern eyerok_pmf s_body_pattern8_execute_pmf;
extern eyerok_pmf s_hand_pattern4_enter_pmf;
extern eyerok_pmf s_body_pattern_running_enter_pmf;
extern eyerok_pmf s_hand_rise_enter_pmf;
extern eyerok_pmf s_body_dormant_execute_pmf;
extern eyerok_pmf s_body_dormant_enter_pmf;
extern eyerok_pmf s_body_pattern6_execute_pmf;
extern eyerok_pmf s_hand_pattern5_enter_pmf;
extern eyerok_pmf s_body_talk_execute_pmf;
extern eyerok_pmf s_body_pattern7_execute_pmf;
extern eyerok_pmf s_hand_defeat_execute_pmf;
extern eyerok_pmf s_hand_waiting_enter_pmf;
extern eyerok_pmf s_body_pattern7_enter_pmf;
extern eyerok_pmf s_hand_pattern5_execute_pmf;
extern eyerok_pmf s_hand_pattern9_enter_pmf;
extern eyerok_pmf s_body_pattern9_execute_pmf;
extern eyerok_pmf s_body_pattern9_enter_pmf;
extern eyerok_pmf s_body_decision_enter_pmf;
extern eyerok_pmf s_body_pattern8_enter_pmf;
extern eyerok_pmf s_hand_pattern7_execute_pmf;
extern eyerok_pmf s_body_pattern6_enter_pmf;
extern eyerok_pmf s_hand_pattern7_enter_pmf;
extern eyerok_pmf s_body_pattern5_execute_pmf;
extern eyerok_pmf s_body_decision_execute_pmf;
extern eyerok_pmf s_hand_pattern6_enter_pmf;
extern eyerok_pmf s_body_pattern4_enter_pmf;
extern eyerok_pmf s_body_pattern4_execute_pmf;
extern eyerok_pmf s_hand_pattern6_execute_pmf;
extern eyerok_pmf s_body_pattern5_enter_pmf;
extern eyerok_pmf s_body_talk_enter_pmf;

ModelFileRef g_iwante_lhand_model_file(ASSET_IWANTE_LHAND_BMD);
ModelFileRef g_iwante_rhand_model_file(ASSET_IWANTE_RHAND_BMD);
ModelFileRef g_iwante_dummy_model_file(ASSET_IWANTE_DUMMY_BMD);
AnimationFileRef g_iwante_damage_l_animation_file(ASSET_IWANTE_DAMAGE_L_BCA);
AnimationFileRef g_iwante_damage_r_animation_file(ASSET_IWANTE_DAMAGE_R_BCA);
AnimationFileRef g_iwante_dead_l_animation_file(ASSET_IWANTE_DEAD_L_BCA);
AnimationFileRef g_iwante_dead_r_animation_file(ASSET_IWANTE_DEAD_R_BCA);
AnimationFileRef g_iwante_wait_end_l_animation_file(ASSET_IWANTE_WAIT_END_L_BCA);
AnimationFileRef g_iwante_wait_end_r_animation_file(ASSET_IWANTE_WAIT_END_R_BCA);
AnimationFileRef g_iwante_wait_l_animation_file(ASSET_IWANTE_WAIT_L_BCA);
AnimationFileRef g_iwante_wait_r_animation_file(ASSET_IWANTE_WAIT_R_BCA);
AnimationFileRef g_iwante_wake_up_l_animation_file(ASSET_IWANTE_WAKE_UP_L_BCA);
AnimationFileRef g_iwante_wake_up_r_animation_file(ASSET_IWANTE_WAKE_UP_R_BCA);
TexPatternFileRef g_iwante_close_l_texture_sequence_file(ASSET_IWANTE_CLOSE_L_BTP);
TexPatternFileRef g_iwante_close_r_texture_sequence_file(ASSET_IWANTE_CLOSE_R_BTP);
TexPatternFileRef g_iwante_open_l_texture_sequence_file(ASSET_IWANTE_OPEN_L_BTP);
TexPatternFileRef g_iwante_open_r_texture_sequence_file(ASSET_IWANTE_OPEN_R_BTP);
CollisionFileRef g_iwante_collision_file(ASSET_IWANTE_KCL);
CollisionFileRef g_iwante_move_l_collision_file(ASSET_IWANTE_MOVE_L_KCL);
CollisionFileRef g_iwante_move_r_collision_file(ASSET_IWANTE_MOVE_R_KCL);
CollisionFileRef g_iwante_wait_l_collision_file(ASSET_IWANTE_WAIT_L_KCL);
CollisionFileRef g_iwante_wait_r_collision_file(ASSET_IWANTE_WAIT_R_KCL);

EyerokState s_body_dormant_state = { s_body_dormant_enter_pmf, s_body_dormant_execute_pmf };
EyerokState s_body_talk_state = { s_body_talk_enter_pmf, s_body_talk_execute_pmf };
EyerokState s_body_decision_state = { s_body_decision_enter_pmf, s_body_decision_execute_pmf };
EyerokState s_body_pattern4_state = { s_body_pattern4_enter_pmf, s_body_pattern4_execute_pmf };
EyerokState s_body_pattern5_state = { s_body_pattern5_enter_pmf, s_body_pattern5_execute_pmf };
EyerokState s_body_pattern6_state = { s_body_pattern6_enter_pmf, s_body_pattern6_execute_pmf };
EyerokState s_body_pattern7_state = { s_body_pattern7_enter_pmf, s_body_pattern7_execute_pmf };
EyerokState s_body_pattern8_state = { s_body_pattern8_enter_pmf, s_body_pattern8_execute_pmf };
EyerokState s_body_pattern9_state = { s_body_pattern9_enter_pmf, s_body_pattern9_execute_pmf };
EyerokState s_body_pattern_running_state
        = { s_body_pattern_running_enter_pmf, s_body_pattern_running_execute_pmf };
EyerokState s_hand_rise_state = { s_hand_rise_enter_pmf, s_hand_rise_execute_pmf };
EyerokState s_hand_waiting_state = { s_hand_waiting_enter_pmf, s_hand_waiting_execute_pmf };
EyerokState s_hand_pattern4_state = { s_hand_pattern4_enter_pmf, s_hand_pattern4_execute_pmf };
EyerokState s_hand_pattern5_state = { s_hand_pattern5_enter_pmf, s_hand_pattern5_execute_pmf };
EyerokState s_hand_pattern6_state = { s_hand_pattern6_enter_pmf, s_hand_pattern6_execute_pmf };
EyerokState s_hand_pattern7_state = { s_hand_pattern7_enter_pmf, s_hand_pattern7_execute_pmf };
EyerokState s_hand_pattern8_state = { s_hand_pattern8_enter_pmf, s_hand_pattern8_execute_pmf };
EyerokState s_hand_pattern9_state = { s_hand_pattern9_enter_pmf, s_hand_pattern9_execute_pmf };
EyerokState s_hand_defeat_state = { s_hand_defeat_enter_pmf, s_hand_defeat_execute_pmf };
