enum DABtnAssetId {
    ASSET_BATTAN_BMD = 0x029c,
    ASSET_BATTAN_KCL = 0x029d,
    ASSET_BATTAN_ATTACK01_BCA = 0x029e,
    ASSET_BATTAN_ATTACK02_BCA = 0x029f,
    ASSET_BATTAN_RECOVER_BCA = 0x02a0,
    ASSET_BATTAN_WALK_BCA = 0x02a1,
    ASSET_BATTAN_WALKSTART_BCA = 0x02a2,
    ASSET_BATTAN_KING_BMD = 0x02a3,
    ASSET_BATTAN_KING_BTP = 0x02a4,
    ASSET_BATTAN_KING_KCL = 0x02a5,
    ASSET_BATTAN_KING_ATTACK01_BCA = 0x02a6,
    ASSET_BATTAN_KING_ATTACK02_BCA = 0x02a7,
    ASSET_BATTAN_KING_DAMAGE_BCA = 0x02a8,
    ASSET_BATTAN_KING_RECOVER_BCA = 0x02a9,
    ASSET_BATTAN_KING_WALK_BCA = 0x02aa,
    ASSET_BATTAN_KING_WALKSTART_BCA = 0x02ab
};

#include "engine/collision/surface_params.h"
#include "game/actors/enemy/whomp.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "menu/message/message_screen.h"
#include "game/camera/camera.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"
#include "game/player/player_dialog_ids.h"
#include "game/actor/enemy_defeat_ids.h"

#define INTRO_STEP_WAIT_PLAYER 0
#define INTRO_STEP_TURN_TO_PLAYER 1
#define INTRO_STEP_TALK 2
#define INTRO_STEP_WAIT_MSG_OPEN 3
#define INTRO_STEP_WAIT_MSG_CLOSE 4
#define INTRO_STEP_WAIT_TALK_END 5
#define INTRO_STEP_START_WALKING 6

#define LIE_STEP_IDLE 0
#define LIE_STEP_HURT_DONE 10
#define LIE_STEP_GET_UP 11

#define DEFEAT_STEP_START_TALK 0
#define DEFEAT_STEP_MESSAGE 1
#define DEFEAT_STEP_WAIT_TALK_END 2
#define DEFEAT_STEP_SPAWN_STAR 3

#define STATE_WAITING 0
#define STATE_WALKING 1
#define STATE_KING_WALKING 2
#define STATE_LEANING_IN 3
#define STATE_FALLING_ON_FACE 4
#define STATE_SLAMMING_DOWN 5
#define STATE_GETTING_UP 6
#define STATE_TURNING_BACK 7
#define STATE_DEFEATED 8
#define STATE_KING_BEATEN 9
#define STATE_WOBBLING 10
#define STATE_KNOCKED_OVER 11

#define ACTOR_YOSHI_EGG 9
#define ACTOR_BATANKING 165
#define ACTOR_PLAYER 191

#define BATTAN_NUM_ANIMS 5
#define BATTAN_KING_NUM_ANIMS 6
#define BATTAN_ANIM_LEAN 0
#define BATTAN_ANIM_LIE 1
#define BATTAN_ANIM_GET_UP 2
#define BATTAN_ANIM_WALK 3
#define BATTAN_ANIM_RECOVER 4
#define BATTAN_KING_HIT_POINTS 3
#define BATTAN_KING_COINS 4
#define BATTAN_SMALL_COINS 6
#define BTN_KING_DEFEAT_COINS 5
#define BTN_STAR_ID_MASK 0xf
#define BTN_STAR_MARKER_TYPE 2
#define BTN_STAR_SPAWN_HOW 4
#define BTN_NUM_PLAYERS 4
#define BTN_POS_SHIFT 3
#define BTN_MSG_INTRO 0xa4
#define BTN_MSG_DEFEAT 0xa5
#define BTN_INTRO_TALK_DIST 215
#define BTN_DEFEAT_TALK_DIST 270
#define BTN_ACTOR_FLAG_TOPPLING 0x2000000
#define BTN_WALK_HALT_FIRST_END 7
#define BTN_WALK_HALT_SECOND_START 0x1e
#define BTN_WALK_HALT_SECOND_END 0x26
#define BTN_CHASE_WARMUP_FRAMES 30
#define BTN_LANDING_DUST_DIST 170
#define BTN_LEAN_TIP_FRAME 15
#define BTN_FALL_HOP_FRAMES 8
#define BTN_KING_TIP_LIFT_SLOPE 0x15
#define BTN_SMALL_TIP_LIFT_SLOPE 0xa
#define BTN_HURT_SHAKE_FRAMES 10
#define BTN_KING_EXTRA_LIE_FRAMES 20
#define BTN_LIE_FRAMES 100
#define BTN_MIN_LIE_FRAMES 30
#define BTN_HURT_RECOVER_FRAMES 30
#define BTN_GET_UP_DELAY_FRAMES 12
#define BTN_TIP_LIFT_FRAMES 48
#define BTN_TURN_FRAMES 32
#define BTN_TURN_WALK_FRAMES 42
#define BTN_WOBBLE_FRAMES 90
#define BTN_WOBBLE_STILL_FRAMES 0x50
#define BTN_KING_LEAN 400
#define BTN_SMALL_LEAN 200
#define BTN_KING_SHADOW_TILT 425
#define BTN_SMALL_SHADOW_TILT 210
#define BTN_SHADOW_ALPHA 0xf
#define BTN_MESH_TILT_DIV_WAITING 32
#define BTN_MESH_TILT_DIV_KING 48
#define BTN_MESH_TILT_DIV_SMALL 102
#define BTN_MESH_SHIFT_SCALE 0x168
#define BTN_DIST_NONE 0x7fffffff
#define BTN_PUSH_DIST 5
#define BTN_KING_BODY_TILT 0x11d
#define BTN_SMALL_BODY_TILT 0x90
#define BTN_APPROACH_DIST 80

namespace Audio {
void load_and_set_music_layer3(unsigned int);
void stop_loaded_music_layer3(void);
}

struct CLPSBlock;

extern "C" {
void btn_get_body_center(FxVec3* out, daBtn_c* self);
}

int is_star_collected_in_cur_level(int star_id);
extern "C" void sound_set_range0(void);
void sound_set_range3(void);
void play_bank3_sound_at_position(unsigned int a, const FxVec3* p);
extern "C" {
int angle_delta(int, int);
}

extern "C" {
extern void hold_d_a_btn(void* mc, void* kcl, void* mtx, int fix, s16 s, void* clps);
}

extern unsigned int g_next_actor_update_mask;
extern u8 g_msg_box_open;
extern u8 g_num_players;
extern u8 g_current_star_id;
extern signed char g_current_sublevel;
extern dCamera_c* g_camera;
extern daPly_c* g_players[];

extern CLPSBlock s_btn_clps;

extern const int s_walk_speed_by_kind[2] = { 0x00003000, 0x00002000 };
extern const int s_fall_speed_by_kind[2] = { 0x00028000, 0x00046000 };

ModelFileRef g_battan_model_file(ASSET_BATTAN_BMD);
ModelFileRef g_battan_king_model_file(ASSET_BATTAN_KING_BMD);
TexPatternFileRef g_battan_king_texture_sequence_file(ASSET_BATTAN_KING_BTP);
AnimationFileRef g_battan_attack01_animation_file(ASSET_BATTAN_ATTACK01_BCA);
AnimationFileRef g_battan_attack02_animation_file(ASSET_BATTAN_ATTACK02_BCA);
AnimationFileRef g_battan_recover_animation_file(ASSET_BATTAN_RECOVER_BCA);
AnimationFileRef g_battan_walk_animation_file(ASSET_BATTAN_WALK_BCA);
AnimationFileRef g_battan_walkstart_animation_file(ASSET_BATTAN_WALKSTART_BCA);
AnimationFileRef g_battan_king_attack01_animation_file(ASSET_BATTAN_KING_ATTACK01_BCA);
AnimationFileRef g_battan_king_attack02_animation_file(ASSET_BATTAN_KING_ATTACK02_BCA);
AnimationFileRef g_battan_king_recover_animation_file(ASSET_BATTAN_KING_RECOVER_BCA);
AnimationFileRef g_battan_king_walk_animation_file(ASSET_BATTAN_KING_WALK_BCA);
AnimationFileRef g_battan_king_walkstart_animation_file(ASSET_BATTAN_KING_WALKSTART_BCA);
AnimationFileRef g_battan_king_damage_animation_file(ASSET_BATTAN_KING_DAMAGE_BCA);
CollisionFileRef g_battan_collision_file(ASSET_BATTAN_KCL);
CollisionFileRef g_battan_king_collision_file(ASSET_BATTAN_KING_KCL);

extern AnimationFileRef* const s_battan_animation_files[5] = {
    &g_battan_attack01_animation_file, &g_battan_attack02_animation_file,  &g_battan_recover_animation_file,
    &g_battan_walk_animation_file,     &g_battan_walkstart_animation_file,
};
extern AnimationFileRef* const s_battan_king_animation_files[6] = {
    &g_battan_king_attack01_animation_file,  &g_battan_king_attack02_animation_file,
    &g_battan_king_recover_animation_file,   &g_battan_king_walk_animation_file,
    &g_battan_king_walkstart_animation_file, &g_battan_king_damage_animation_file,
};

CLPSBlock s_battan_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH },
      CLPS_UNUSED_ENTRY,
      CLPS_UNUSED_ENTRY },
};
CollisionFileRef* s_btn_collision_files[2] = {
    &g_battan_collision_file,
    &g_battan_king_collision_file,
};

int s_tip_lift_curve[96] = {
    0x00025000, 0x0002c000, 0x00030000, 0x00034000, 0x00038000, 0x00040000, 0x00046000, 0x0004a000,
    0x0004e000, 0x00054000, 0x00052000, 0x00050000, 0x0004c000, 0x00048000, 0x00044000, 0x00040000,
    0x0003c000, 0x00034000, 0x0002c000, 0x00028000, 0x00024000, 0x00024000, 0x00020000, 0x0001c000,
    0x0001c000, 0x00018000, 0x00014000, 0x00010000, 0x0000c000, 0x00008000, 0x00004000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00053000, 0x00053000, 0x00063000, 0x00078000, 0x00095000, 0x000a8000, 0x000b7000, 0x000c4000,
    0x000c4000, 0x000c4000, 0x000c4000, 0x000be000, 0x000b6000, 0x000ae000, 0x000a8000, 0x0009a000,
    0x0008c000, 0x00088000, 0x00080000, 0x00078000, 0x00070000, 0x00068000, 0x00060000, 0x00058000,
    0x00058000, 0x00058000, 0x00054000, 0x00040000, 0x00030000, 0x0001e000, 0x0000a000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
};

daBtn_c::state_func s_btn_states[12] = {
    &daBtn_c::update_waiting,     &daBtn_c::update_walking,         &daBtn_c::update_king_walking,
    &daBtn_c::update_leaning_in,  &daBtn_c::update_falling_on_face, &daBtn_c::update_slamming_down,
    &daBtn_c::update_getting_up,  &daBtn_c::update_turning_back,    &daBtn_c::update_defeated,
    &daBtn_c::update_king_beaten, &daBtn_c::update_wobbling,        &daBtn_c::update_knocked_over,
};

namespace vecret {
extern "C" FxVec3 btn_get_body_center(void* thiz);
}

daBtn_c* da_btn_c_class_init_batan()
{
    return new daBtn_c();
}

daBtn_c* da_btn_c_class_init_batanking()
{
    return new daBtn_c();
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

int daBtn_c::init_resources()
{
    int anim_idx;
    u8 idx;
    void* bmd;
    void* anim;
    int i;

    if (is_actor_id(this, ACTOR_BATANKING)) {
        m_is_king = 1;
        bmd = dExtSimpleModel_c::load_file(g_battan_king_model_file);
        m_anm_model.set_file((BMDFile*)bmd, 1, -1);
        anim_idx = 0;
        do {
            dExtFrameCtrl_c::load_file(*s_battan_king_animation_files[anim_idx]);
            anim_idx += 1;
        } while (anim_idx < BATTAN_KING_NUM_ANIMS);
        dExtAnmTexPat_c::load_file(g_battan_king_texture_sequence_file);
    } else {
        m_is_king = 0;
        bmd = dExtSimpleModel_c::load_file(g_battan_model_file);
        m_anm_model.set_file((BMDFile*)bmd, 1, -1);
        anim_idx = 0;
        do {
            dExtFrameCtrl_c::load_file(*s_battan_animation_files[anim_idx]);
            anim_idx += 1;
        } while (anim_idx < BATTAN_NUM_ANIMS);
    }

    idx = m_is_king;
    dBgW_Kc::load_file(*s_btn_collision_files[idx]);

    if (m_shadow_model.init_cuboid() == 0) {
        return 0;
    }

    if (m_is_king != 0) {
        m_hit_points = BATTAN_KING_HIT_POINTS;
        dExtAnmTexPat_c::prepare(
                *(BMDFile*)g_battan_king_model_file.file_ptr,
                *(BTPFile*)g_battan_king_texture_sequence_file.file_ptr
        );
        m_texture_sequence.set_file(
                *(BTPFile*)g_battan_king_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
        );
        m_texture_sequence.set_flags(ANIM_PLAY_ONCE);
        m_texture_sequence.speed = FX32_ONE;
        m_texture_sequence.curr_frame = 0;
        mStarID = (create_param & BTN_STAR_ID_MASK);
        m_track_star_id = track_star(mStarID, BTN_STAR_MARKER_TYPE);
    } else {
        m_hit_points = 1;
    }

    update_model_and_shadow();
    update_clsn_matrix();

    idx = m_is_king;
    if (idx == 0) {
        m_moving_mesh_collider.dBgW_KcMbg::set_file(
                (KCLFile*)s_btn_collision_files[idx]->file_ptr,
                m_mesh_matrix,
                FX32_CONST(0.0999),
                m_angle.y,
                s_battan_clps_block
        );
    } else {
        m_moving_mesh_collider.dBgW_KcMbg::set_file(
                (KCLFile*)s_btn_collision_files[idx]->file_ptr,
                m_mesh_matrix,
                FX32_CONST(1.0),
                m_angle.y,
                s_btn_clps
        );
    }

    m_moving_mesh_collider.set_shallow_only();
    m_moving_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);

    {
        FxVec3 depth_dir;
        depth_dir.x = 0;
        depth_dir.y = 0;
        depth_dir.z = FX32_ONE;
        m_moving_mesh_collider.set_depth_dir(&depth_dir);
    }

    m_moving_mesh_collider.set_depth_dir_min_dot(FX32_CONST(0.707));

    m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);

    m_state = STATE_WAITING;
    m_target_angle = m_prev_angle.y;
    m_sub_state = 0;
    m_sub_timer = 0;

    idx = m_is_king;
    anim = s_battan_animation_files[idx * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->file_ptr;
    m_anm_model.set_anim((BCAFile*)anim, ANIM_LOOP, FX32_ONE, 0);

    m_spawn_pos.x = m_pos.x;
    m_spawn_pos.y = m_pos.y;
    m_spawn_pos.z = m_pos.z;
    m_spawn_angle_x = m_angle.x;
    m_spawn_angle_y = m_angle.y;
    m_spawn_angle_z = m_angle.z;

    if (m_is_king != 0) {
        m_vert_accel = -FX32_CONST(8);
    } else {
        m_vert_accel = -FX32_CONST(4.5);
    }
    m_terminal_velocity = -FX32_CONST(49);

    m_pounded = 0;
    m_touched = 0;

    if (m_is_king != 0) {
        m_coins_left = BATTAN_KING_COINS;
    } else {
        m_coins_left = BATTAN_SMALL_COINS;
    }

    m_tip_lift = 0;
    m_should_render = 1;
    m_player_squashed = 0;
    m_resume_pending = 0;
    m_state_timer = 0;

    i = 0;
    do {
        m_players[i] = 0;
        i += 1;
    } while (i < BTN_NUM_PLAYERS);

    {
        s32 cnt = g_num_players;
        if (cnt > 0) {
            i = 0;
            do {
                daPly_c* v = g_players[i];
                m_players[i] = v;
                i += 1;
            } while (i < cnt);
        }
    }

    if (m_is_king != 0 && g_current_sublevel == SUBLEVEL_BATTAN_KING_MAP && g_current_star_id != 1
        && is_star_collected_in_cur_level(1) != 0) {
        mark_for_destruction();
        return 0;
    }

    return 1;
}

int daBtn_c::behavior()
{
    if (m_is_king != 0 && m_state != STATE_KING_BEATEN) {
        if (dist_to_c_player() < FX32_CONST(6000)) {
            g_camera->m_framed_actor = this;
        }
    }

    track_nearest_players();
    update_pos(0);

    if (m_horz_speed != 0) {
        if (is_going_off_cliff(m_with_mesh_clsn, FX32_CONST(60), DEG(56.997), false, false, FX32_CONST(50))) {
            m_pos.x = m_safe_pos.x;
            m_pos.y = m_safe_pos.y;
            m_pos.z = m_safe_pos.z;
        } else {
            m_safe_pos.x = m_pos.x;
            m_safe_pos.y = m_pos.y;
            m_safe_pos.z = m_pos.z;
        }
    } else {
        m_safe_pos.x = m_pos.x;
        m_safe_pos.y = m_pos.y;
        m_safe_pos.z = m_pos.z;
    }

    update_wm_clsn(m_with_mesh_clsn, 0);

    {
        int idx = m_state;
        state_func* step = &s_btn_states[idx];
        (this->**step)();

        {
            m_state_timer++;
            if (idx != m_state) {
                m_state_timer = 0;
                m_sub_state = 0;
            }
        }
    }

    update_model_and_shadow();

    if (is_clsn_out_of_range(0) == 0 || enable_clsn_near_egg() != 0) {
        update_clsn_matrix();
    }

    m_touched = 0;
    return 1;
}

int daBtn_c::render()
{
    if (m_should_render == 0)
        return 1;
    if (m_is_king != 0)
        m_texture_sequence.refresh_frame(m_anm_model.data);
    m_anm_model.render(0);
    return 1;
}

int daBtn_c::cleanup_resources()
{
    int i;
    if (m_moving_mesh_collider.is_enabled())
        m_moving_mesh_collider.disable();
    s_btn_collision_files[m_is_king]->release();
    if (m_is_king) {
        g_battan_king_model_file.release();
        for (i = 0; i < BATTAN_KING_NUM_ANIMS; i++)
            s_battan_king_animation_files[i]->release();
        g_battan_king_texture_sequence_file.release();
    } else {
        g_battan_model_file.release();
        for (i = 0; i < BATTAN_NUM_ANIMS; i++)
            s_battan_animation_files[i]->release();
    }
    return 1;
}

void daBtn_c::update_waiting()
{
    FxVec3 pos;

    if (m_anm_model.finished() != 0) {
        m_anm_model.set_anim(
                (BCAFile*)s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->file_ptr,
                ANIM_LOOP,
                FX32_ONE,
                0
        );
    }

    if (m_is_king != 0) {
        m_anm_model.advance();
        m_anm_model.speed = FX32_ONE;

        switch (m_sub_state) {
            case INTRO_STEP_WAIT_PLAYER:
                if (m_nearest_dist < FX32_CONST(400)) {
                    daPly_c* p = m_players[m_nearest_player];
                    if (p->m_pos.y >= m_pos.y - FX32_CONST(10)) {
                        if (p->start_talk(*this, true) != 0) {
                            m_sub_state++;
                        }
                        break;
                    }
                }
                m_hit_points = BATTAN_KING_HIT_POINTS;
                break;
            case INTRO_STEP_TURN_TO_PLAYER:
                if (approach_linear(m_prev_angle.y, m_target_angle, DEG(11.25)) != 0) {
                    m_sub_state++;
                }
                m_angle.y = m_prev_angle.y;
                break;
            case INTRO_STEP_TALK:
                if (m_players[m_nearest_player]->get_talk_state() == PLAYER_TALK_STARTING) {
                    u16 ang;
                    int y;
                    {
                        daPly_c* p = m_players[m_nearest_player];
                        int* src = &p->m_pos.x;
                        pos.x = src[0];
                        pos.y = src[1];
                        pos.z = src[2];
                    }
                    ang = ::vec3_horz_angle(&pos, &m_pos);
                    y = pos.y + FX32_CONST(150);
                    pos.x = FX_SinIdx(ang >> 4) * BTN_INTRO_TALK_DIST + pos.x;
                    pos.z = FX_CosIdx(ang >> 4) * BTN_INTRO_TALK_DIST + pos.z;
                    pos.y = y;
                    if (m_players[m_nearest_player]->show_message(*this, BTN_MSG_INTRO, &pos, 0, 0) != 0) {
                        m_sub_state++;
                        DialogMessage::prepare_talk();
                        play_bank3_sound_at(NCS_SE_SCT_BTK_VOICE, &m_cam_space_pos);
                    }
                }
                break;
            case INTRO_STEP_WAIT_MSG_OPEN:
                if (g_msg_box_open != 0) {
                    m_sub_state++;
                }
                break;
            case INTRO_STEP_WAIT_MSG_CLOSE:
                if (g_msg_box_open == 0) {
                    Audio::load_and_set_music_layer3(NCS_BGM_BOSS);
                    sound_set_range3();
                    DialogMessage::end_talk();
                    m_sub_state++;
                }
                break;
            case INTRO_STEP_WAIT_TALK_END:
                if (m_players[m_nearest_player]->get_talk_state() == PLAYER_TALK_NONE) {
                    m_sub_state++;
                }
                break;
            case INTRO_STEP_START_WALKING:
                m_state = STATE_KING_WALKING;
                m_anm_model.set_anim(
                        (BCAFile*)s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]
                                ->file_ptr,
                        ANIM_LOOP,
                        FX32_ONE,
                        0
                );
                break;
        }
        play_sfx_from_pound_animation();
    } else {
        if (m_nearest_dist < FX32_CONST(1000)) {
            m_state = STATE_WALKING;
            m_anm_model.set_anim(
                    (BCAFile*)s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]
                            ->file_ptr,
                    ANIM_LOOP,
                    FX32_ONE,
                    0
            );
        }
        m_anm_model.advance();
    }
}

void daBtn_c::update_walking()
{
    unsigned int frame;
    int king;
    u8 idx;
    unsigned int q;
    AnimationFileRef* walk;
    BCAFile* cur;
    void* want;
    int lim;

    idx = m_is_king;
    q = m_anm_model.curr_frame;
    walk = s_battan_animation_files[((int)idx * BATTAN_NUM_ANIMS) + BATTAN_ANIM_WALK];
    cur = m_anm_model.file;
    want = walk->file_ptr;
    frame = (unsigned short)(q >> 12);

    if (cur != want) {
        if (frame < 3) {
            m_horz_speed = 0;
        } else {
            king = idx;
            m_horz_speed = s_walk_speed_by_kind[king];
        }
        if (m_anm_model.finished() != 0) {
            m_anm_model.set_anim(
                    (BCAFile*)s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]
                            ->file_ptr,
                    ANIM_LOOP,
                    FX32_ONE,
                    0
            );
        }
    } else {
        king = idx;
        m_horz_speed = s_walk_speed_by_kind[king];
    }

    if (g_current_sublevel == SUBLEVEL_KOOPA3_MAP)
        lim = FX32_CONST(200);
    else
        lim = FX32_CONST(700);
    m_anm_model.speed = FX32_ONE;
    if (::vec3_horz_dist(&m_pos, &m_spawn_pos) > lim) {
        m_state = STATE_TURNING_BACK;
        m_anm_model.set_anim(
                (BCAFile*)s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->file_ptr,
                ANIM_LOOP,
                FX32_ONE,
                0
        );
        m_flags &= ~BTN_ACTOR_FLAG_TOPPLING;
    } else {
        if (m_front_dist < FX32_CONST(1500)) {
            m_horz_speed = FX32_CONST(9);
            m_anm_model.speed = s_walk_speed_by_kind[m_is_king];
        }
        if (m_anm_model.file
            == s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->file_ptr) {
            if (m_front_dist < FX32_CONST(200)) {
                m_state = STATE_LEANING_IN;
                m_anm_model.set_anim(
                        (BCAFile*)s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS]->file_ptr,
                        ANIM_PLAY_ONCE,
                        FX32_ONE,
                        0
                );
            }
        }
    }

    if (m_anm_model.file
        == s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->file_ptr) {
        if (frame <= BTN_WALK_HALT_FIRST_END
            || (frame >= BTN_WALK_HALT_SECOND_START && frame <= BTN_WALK_HALT_SECOND_END)) {
            m_horz_speed = 0;
            if (m_step_played == 0) {
                m_step_played = 1;
                play_bank3_sound_at(NCS_SE_SCT_BTN_WALK, &m_cam_space_pos);
            }
        } else {
            m_step_played = 0;
        }
    }

    m_anm_model.advance();
}

void daBtn_c::update_king_walking()
{
    daPly_c* r;

    if (m_anm_model.file
        != s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->file_ptr) {
        if (m_anm_model.finished() != 0) {
            m_anm_model.set_anim(
                    (BCAFile*)s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]
                            ->file_ptr,
                    ANIM_LOOP,
                    FX32_ONE,
                    0
            );
        }
    }

    m_horz_speed = s_walk_speed_by_kind[m_is_king];
    m_anm_model.speed = FX32_ONE;
    push_nearest_player();

    approach_linear(m_prev_angle.y, m_target_angle, DEG(2.812));
    m_angle.y = m_prev_angle.y;

    if (m_state_timer > BTN_CHASE_WARMUP_FRAMES) {
        if (m_front_dist < FX32_CONST(1500)) {
            m_horz_speed = FX32_CONST(13.5);
            m_anm_model.speed = FX32_CONST(3);
        }
        r = m_players[m_front_player];
        if (r->m_is_mega == 0) {
            if (m_front_dist < FX32_CONST(400)) {
                m_anm_model.set_anim(
                        (BCAFile*)s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS]->file_ptr,
                        ANIM_PLAY_ONCE,
                        FX32_ONE,
                        0
                );
                m_state = STATE_LEANING_IN;
            }
        }
    }

    play_sfx_from_pound_animation();
    m_anm_model.advance();

    r = m_players[m_nearest_player];
    if (r != 0) {
        if (m_pos.y - r->m_pos.y <= FX32_CONST(895))
            return;
    }

    {
        s16 t;
        void* anim;
        int five_value;
        AnimationFileRef* const* tab;
        dExtAnmModel_c* ma;

        Audio::stop_loaded_music_layer3();
        sound_set_range0();
        m_state = STATE_WAITING;
        m_pos.x = m_spawn_pos.x;
        m_pos.y = m_spawn_pos.y;
        five_value = BATTAN_NUM_ANIMS;
        m_pos.z = m_spawn_pos.z;
        tab = s_battan_animation_files;
        t = m_spawn_angle_x;
        ma = &m_anm_model;
        m_angle.x = t;
        t = m_spawn_angle_y;
        m_angle.y = t;
        t = m_spawn_angle_z;
        m_angle.z = t;
        t = m_spawn_angle_x;
        m_prev_angle.x = t;
        t = m_spawn_angle_y;
        m_prev_angle.y = t;
        t = m_spawn_angle_z;
        m_prev_angle.z = t;
        m_texture_sequence.curr_frame = 0;
        m_horz_speed = 0;
        anim = tab[m_is_king * five_value + BATTAN_ANIM_WALK]->file_ptr;
        (ma)->set_anim((BCAFile*)anim, ANIM_LOOP, FX32_ONE, 0);
    }
}

void daBtn_c::play_sfx_from_pound_animation()
{
    unsigned int frame;
    FxVec3 v[2];
    s16 t;
    s32 px, pz;

    {
        unsigned int q;
        u8 i;
        AnimationFileRef* e;
        BCAFile* cur;
        void* want;
        i = m_is_king;
        q = m_anm_model.curr_frame;
        e = s_battan_animation_files[i * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK];
        cur = m_anm_model.file;
        want = e->file_ptr;
        frame = (unsigned short)(q >> 12);
        if (cur != want)
            return;
    }

    if (frame <= BTN_WALK_HALT_FIRST_END
        || (frame >= BTN_WALK_HALT_SECOND_START && frame <= BTN_WALK_HALT_SECOND_END)) {
        m_horz_speed = 0;
        if (m_step_played != 0)
            return;
        m_step_played = 1;
        play_bank3_sound_at(NCS_SE_SCT_BTN_WALK, &m_cam_space_pos);

        if ((g_next_actor_update_mask & ACTOR_UPDATE_MASK_TALK) == 0) {
            v[1].x = m_pos.x;
            v[1].y = m_pos.y;
            v[1].z = m_pos.z;
            earthquake(v[1], FX32_CONST(800));
        }

        {
            s16 a0 = m_angle.y;
            s16 angle_b = m_body_yaw;
            s32 py;
            px = m_pos.x;
            v[0].x = px;
            py = m_pos.y;
            t = (a0 + angle_b + DEG(90));
            v[0].y = py;
            pz = m_pos.z;
            v[0].z = pz;
            v[0].y = py + FX32_CONST(40);
        }

        if (frame <= BTN_WALK_HALT_FIRST_END) {
            s16 sn = FX_SinIdx((u16)t >> 4);
            s16 cs = FX_CosIdx((u16)t >> 4);
            v[0].x = px - sn * BTN_LANDING_DUST_DIST;
            v[0].z = pz - cs * BTN_LANDING_DUST_DIST;
        } else {
            s16 sn = FX_SinIdx((u16)t >> 4);
            s16 cs = FX_CosIdx((u16)t >> 4);
            v[0].x = px + sn * BTN_LANDING_DUST_DIST;
            v[0].z = pz + cs * BTN_LANDING_DUST_DIST;
        }
        ParticleFx::EffectSystem::new_simple(PTCL_LANDING_DUST, v[0].x, v[0].y, v[0].z);
    } else {
        m_step_played = 0;
    }
}

void daBtn_c::update_leaning_in()
{
    m_horz_speed = 0;
    m_anm_model.advance();
    if (!m_anm_model.will_hit_frame(BTN_LEAN_TIP_FRAME))
        return;
    m_state = STATE_FALLING_ON_FACE;
    m_flags |= BTN_ACTOR_FLAG_TOPPLING;
}

void daBtn_c::update_falling_on_face()
{
    m_moving_mesh_collider.clear_shallow_only();
    m_moving_mesh_collider.set_depth_by_dir();
    m_anm_model.advance();
    if (m_state_timer == 0)
        m_speed.y = s_fall_speed_by_kind[m_is_king];
    if (m_state_timer < BTN_FALL_HOP_FRAMES)
        return;
    if (m_is_king) {
        m_pitch_speed += DEG(1.67);
    } else {
        m_pitch_speed += DEG(1.406);
    }
    m_angle.x += m_pitch_speed;
    if (m_angle.x > DEG(90)) {
        m_pitch_speed = 0;
        m_angle.x = DEG(90);
        m_state = STATE_SLAMMING_DOWN;
        play_bank3_sound_at(NCS_SE_SCT_BTN_PRESS, &m_cam_space_pos);
    }
    if (m_is_king) {
        m_tip_lift = m_angle.x * BTN_KING_TIP_LIFT_SLOPE;
        if (m_tip_lift >= FX32_CONST(83))
            m_tip_lift = FX32_CONST(83);
    } else {
        m_tip_lift = m_angle.x * BTN_SMALL_TIP_LIFT_SLOPE;
        if (m_tip_lift >= FX32_CONST(37))
            m_tip_lift = FX32_CONST(37);
    }
}

void daBtn_c::update_slamming_down()
{
    FxVec3 v;
    FxVec3 a;
    FxVec3 b;
    if (m_sub_state)
        return;
    if (!m_with_mesh_clsn.is_on_ground())
        return;
    m_speed.y = 0;
    m_moving_mesh_collider.clear_depth_by_dir();
    m_moving_mesh_collider.set_shallow_only();
    m_sub_state++;
    m_anm_model.set_anim(
            (BCAFile*)s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS + BATTAN_ANIM_LIE]->file_ptr,
            ANIM_PLAY_ONCE,
            FX32_ONE,
            0
    );
    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    earthquake(v, FX32_CONST(2000));
    m_state = STATE_GETTING_UP;
    m_moving_mesh_collider.set_stood_on_callback(daBtn_c::on_stood_upon);
    if (m_is_king != 0) {
        btn_get_body_center(&a, this);
        spawn_boss_landing_dust(&a, 0);
    } else {
        btn_get_body_center(&b, this);
        landing_dust_at(b, false);
    }
}

#pragma long_calls on
void daBtn_c::on_stood_upon(dBgW* collider, dActor_c* owner, dActor_c* other)
{
    static_cast<daBtn_c*>(owner)->on_stood_on(other);
}
#pragma long_calls off

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

void daBtn_c::on_stood_on(dActor_c* other)
{
    FxVec3 v1, v2;
    FxVec3 w1, w2;
    if (!is_player_actor(other))
        return;
    m_touched = 1;
    if (((daPly_c*)other)->is_ground_pounding() != 0) {
        if (m_resume_pending != 0 && m_is_king != 0) {
            if (m_resume_state == STATE_WAITING)
                return;
        }
        m_pounded = 1;
        m_pounder = (daPly_c*)other;
        return;
    }
    if (m_coin_given != 0)
        return;
    if (m_is_king == 0) {
        if (dec_if_above0_byte(&m_coins_left) == 0)
            return;
        const FxVec3& p = other->m_pos;
        v1 = p;
        w1 = v1;
        spawn_coins(w1, 1, FX32_CONST(8), 0);
        m_coin_given = 1;
        return;
    }
    {
        u32 t = m_state;
        if (t - 1 > 1)
            return;
        const FxVec3& p = other->m_pos;
        v2 = p;
        if (v2.y - m_pos.y < FX32_CONST(700))
            return;
        if (dec_if_above0_byte(&m_coins_left) == 0)
            return;
        w2 = v2;
        spawn_coins(w2, 1, FX32_CONST(8), 0);
        m_coin_given = 1;
        return;
    }
}

void daBtn_c::king_on_ground()
{
    m_anm_model.advance();
    m_coin_given = 0;
    if (m_sub_state == LIE_STEP_IDLE) {
        if (m_pounded != 0) {
            m_pounded = 0;
            m_hit_points--;
            play_bank3_sound_at_position(NCS_SE_SCT_BTK_DOWN, &m_cam_space_pos);
            {
                s32* p = &m_pounder->m_pos.x;
                ParticleFx::EffectSystem::new_simple(PTCL_WHOMP_POUNDED, p[0], p[1], p[2]);
            }
            if (m_hit_points == 0) {
                m_anm_model.set_anim(
                        (BCAFile*)g_battan_king_damage_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
                m_state = STATE_DEFEATED;
            } else {
                m_anm_model.set_anim(
                        (BCAFile*)g_battan_king_damage_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
                m_pounder = 0;
                m_texture_sequence.advance();
                m_sub_state++;
            }
        }
        m_sub_timer = 0;
        return;
    } else {
        unsigned short v;
        m_sub_timer++;
        v = m_sub_timer;
        if (v <= BTN_HURT_SHAKE_FRAMES) {
            if (v % 2) {
                m_pos.y += FX32_CONST(16);
            } else {
                m_pos.y -= FX32_CONST(16);
            }
            return;
        }
        m_sub_state = LIE_STEP_HURT_DONE;
        m_sub_timer = 0;
    }
}

void daBtn_c::touch_ground()
{
    FxVec3 v1;
    FxVec3 w1;
    m_anm_model.advance();
    if (m_sub_state == LIE_STEP_IDLE) {
        if (m_touched != 0) {
            if (m_pounded != 0) {
                int x = m_pos.x;
                v1.x = x;
                int y = m_pos.y;
                v1.y = y;
                int z = m_pos.z;
                y = y + FX32_CONST(120);

                w1.x = x;
                v1.z = z;
                w1.z = z;
                v1.y = y;
                w1.y = y;

                spawn_coins(w1, BTN_KING_DEFEAT_COINS, FX32_CONST(8), 0);
                m_state = STATE_DEFEATED;
            } else {
                m_sub_state++;
            }
        } else {
            m_coin_given = 0;
        }
    } else {
        if (m_touched == 0)
            m_sub_state = LIE_STEP_IDLE;
    }
}

void daBtn_c::update_getting_up()
{
    u8 st = m_sub_state;

    if (st < LIE_STEP_HURT_DONE) {
        m_horz_speed = 0;
        m_pitch_speed = 0;
        m_unused_pitch_word_a = 0;
        m_unused_pitch_word_b = 0;
        if (m_is_king != 0)
            king_on_ground();
        else
            touch_ground();

        {
            int lim = m_is_king * BTN_KING_EXTRA_LIE_FRAMES + BTN_LIE_FRAMES;
            u16 cur = m_state_timer;
            if (cur <= lim) {
                if (m_player_squashed != 1)
                    return;
                if (cur <= BTN_MIN_LIE_FRAMES)
                    return;
            }
            m_player_squashed = 0;
            m_sub_state = LIE_STEP_GET_UP;
            m_anm_model.set_anim(
                    (BCAFile*)s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS + BATTAN_ANIM_GET_UP]
                            ->file_ptr,
                    ANIM_PLAY_ONCE,
                    FX32_ONE,
                    0
            );
            m_sub_timer = 0;
            return;
        }
    }

    if (st == LIE_STEP_HURT_DONE) {
        m_anm_model.advance();
        m_sub_timer++;
        if (m_sub_timer <= BTN_HURT_RECOVER_FRAMES)
            return;
        m_player_squashed = 0;
        m_sub_state++;
        m_anm_model.set_anim(
                (BCAFile*)s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS + BATTAN_ANIM_GET_UP]
                        ->file_ptr,
                ANIM_PLAY_ONCE,
                FX32_ONE,
                0
        );
        m_sub_timer = 0;
        return;
    }

    if (m_angle.x > 0) {
        if (m_sub_timer >= BTN_GET_UP_DELAY_FRAMES) {
            m_pitch_speed = -DEG(3.604);
            m_angle.x += m_pitch_speed;
        }
        m_sub_timer++;
    } else {
        m_pitch_speed = 0;
        m_angle.x = 0;
        if (m_anm_model.finished() != 0) {
            m_anm_model.set_anim(
                    (BCAFile*)s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS + BATTAN_ANIM_RECOVER]
                            ->file_ptr,
                    ANIM_PLAY_ONCE,
                    FX32_ONE,
                    0
            );

            if (m_is_king == 0) {
                m_moving_mesh_collider.set_stood_on_callback(0);
            }
            m_touched = 0;
            m_pounded = 0;
            if (m_resume_pending != 0) {
                m_state = m_resume_state;
                m_resume_pending = 0;
                if (m_state == STATE_TURNING_BACK)
                    m_resume_state = STATE_KNOCKED_OVER;
                return;
            }
            if (m_is_king != 0)
                m_state = STATE_KING_WALKING;
            else
                m_state = STATE_WALKING;
            return;
        }
    }

    m_anm_model.advance();
    {
        u8 v;
        unsigned int q;
        int m;
        v = m_is_king;
        q = m_anm_model.curr_frame;
        m = v * BTN_TIP_LIFT_FRAMES;
        m_tip_lift = s_tip_lift_curve[m + ((unsigned short)(q >> 12))];
    }
}

void daBtn_c::update_turning_back()
{
    if ((unsigned int)(m_resume_state - STATE_WOBBLING) <= 1) {
        m_sub_state = m_saved_sub_state;
        m_state_timer = m_saved_state_timer + 1;
        m_resume_state = STATE_TURNING_BACK;
    }
    if (m_sub_state == 0) {
        m_horz_speed = 0;
        m_anm_model.speed = FX32_CONST(2);
        if (m_state_timer >= BTN_TURN_FRAMES) {
            m_sub_state++;
        } else {
            m_prev_angle.y += DEG(5.625);
            m_angle.y = m_prev_angle.y;
        }
    } else {
        m_horz_speed = s_walk_speed_by_kind[m_is_king];
        if (m_state_timer > BTN_TURN_WALK_FRAMES) {
            m_state = STATE_WALKING;
            m_anm_model.set_anim(
                    (BCAFile*)s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]
                            ->file_ptr,
                    ANIM_LOOP,
                    FX32_ONE,
                    0
            );
        }
    }
    m_anm_model.advance();
}

void daBtn_c::update_defeated()
{
    FxVec3 pos;
    FxVec3 star_pos;
    FxVec3 v;
    FxVec3 v2;
    FxVec3 dp;
    FxVec3 dp2;

    if (m_is_king != 0) {
        switch (m_sub_state) {
            case DEFEAT_STEP_START_TALK:
                if (m_pounder->start_talk(*this, true) == 0)
                    return;
                m_sub_state++;
                return;
            case DEFEAT_STEP_MESSAGE:
                if (m_pounder->get_talk_state() != PLAYER_TALK_STARTING)
                    return;
                {
                    pos = m_players[m_nearest_player]->m_pos;
                    unsigned short ang = ::vec3_horz_angle(&pos, &m_pos);
                    pos.y += FX32_CONST(50);
                    pos.x = FX_SinIdx(ang >> 4) * BTN_DEFEAT_TALK_DIST + pos.x;
                    pos.z = FX_CosIdx(ang >> 4) * BTN_DEFEAT_TALK_DIST + pos.z;
                    if (m_pounder->show_message(*this, BTN_MSG_DEFEAT, &pos, 0, 0) == 0)
                        return;
                    m_sub_state++;
                    play_bank3_sound_at(NCS_SE_SCT_BTK_VOICE, &m_cam_space_pos);
                }
                return;
            case DEFEAT_STEP_WAIT_TALK_END:
                if (m_pounder->get_talk_state() != PLAYER_TALK_NONE)
                    return;
                m_sub_state++;
                return;
            case DEFEAT_STEP_SPAWN_STAR:
                m_state = STATE_KING_BEATEN;
                star_pos = m_pos;
                star_pos.y += FX32_CONST(100);
                play_bank3_sound_at(NCS_SE_SCT_BTN_PRESS, &m_cam_space_pos);
                Audio::stop_loaded_music_layer3();
                sound_set_range0();
                btn_get_body_center(&v, this);
                v.y += FX32_CONST(80);
                dp = v;
                triple_poof_dust_at(dp);
                ParticleFx::EffectSystem::new_simple(PTCL_WHOMP_KING_DEFEAT, v.x, v.y, v.z);
                m_should_render = 0;
                untrack_and_spawn_star(m_track_star_id, mStarID, star_pos, BTN_STAR_SPAWN_HOW);
                if (m_moving_mesh_collider.is_enabled() != 0)
                    m_moving_mesh_collider.disable();
                mark_for_destruction();
                return;
        }
    } else {
        play_bank3_sound_at(NCS_SE_SCT_BTN_PRESS, &m_cam_space_pos);
        btn_get_body_center(&v2, this);
        v2.y += FX32_CONST(40);
        dp2 = v2;
        poof_dust_at(dp2);
        ParticleFx::EffectSystem::new_simple(PTCL_WHOMP_DEFEAT, v2.x, v2.y, v2.z);
        mark_for_destruction();
    }
}

void daBtn_c::update_king_beaten()
{ }

void daBtn_c::update_wobbling()
{
    if (m_wobble_timer-- != 0) {
        u32 t = m_wobble_timer;
        if (t <= BTN_WOBBLE_STILL_FRAMES) {
            m_angle.x = 0;
            return;
        }
        {
            s32 amp = ((t - BTN_WOBBLE_STILL_FRAMES) << 6);
            u16 ang = (s16)(t << 13);
            m_angle.x = FX_MUL(amp, FX_SinIdx(ang >> 4));
        }
        return;
    }
    m_state = m_resume_state;
    if (m_state == STATE_TURNING_BACK)
        m_resume_state = STATE_WOBBLING;
    m_resume_pending = 0;
}

void daBtn_c::update_knocked_over()
{
    m_anm_model.advance();
    if (m_anm_model.finished()) {
        if (m_is_king)
            m_pitch_speed += DEG(1.23);
        else
            m_pitch_speed += DEG(1.76);
        m_angle.x += m_pitch_speed;
        if (m_angle.x > DEG(90)) {
            m_pitch_speed = 0;
            m_angle.x = DEG(90);
            m_state = STATE_SLAMMING_DOWN;
            play_bank3_sound_at(NCS_SE_SCT_BTN_PRESS, &m_cam_space_pos);
        }
        if (m_is_king) {
            m_tip_lift = m_angle.x * BTN_KING_TIP_LIFT_SLOPE;
            if (m_tip_lift >= FX32_CONST(83))
                m_tip_lift = FX32_CONST(83);
        } else {
            m_tip_lift = m_angle.x * BTN_SMALL_TIP_LIFT_SLOPE;
            if (m_tip_lift >= FX32_CONST(37))
                m_tip_lift = FX32_CONST(37);
        }
        return;
    }
    m_pos.y += (m_is_king + 1) << 15;
}

int daBtn_c::is_clsn_out_of_range(int range)
{
    FxVec3 v;
    daPly_c* player;
    int dist;
    int y;

    if (m_should_render == 0) {
        if (m_moving_mesh_collider.is_enabled())
            m_moving_mesh_collider.disable();
        return 1;
    }

    if (m_is_king != 0 && m_state != STATE_WAITING) {
        if (!m_moving_mesh_collider.is_enabled())
            m_moving_mesh_collider.enable_for(this);
        return 0;
    }

    v.x = m_pos.x;
    y = m_pos.y;
    v.y = y;
    v.z = m_pos.z;
    if (range == 0) {
        int radius = m_clip_radius;
        v.y = y + m_clip_offset_y;
        range = radius << 3;
    }

    player = closest_player();
    dist = ::vec3_dist(&v, &player->m_pos);
    if (dist > range) {
        if (m_moving_mesh_collider.is_enabled())
            m_moving_mesh_collider.disable();
        return 1;
    }

    if (!m_moving_mesh_collider.is_enabled())
        m_moving_mesh_collider.enable_for(this);
    return 0;
}

void daBtn_c::update_model_and_shadow()
{
    FxVec3 pos;
    FxVec3 asr;
    int shadow_rad;
    int tilt_sin;
    int lean;
    ModelJoint* bone;

    matrix4_x3_from_rotation_xyz_ext(&m_anm_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);

    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = (m_pos.y + m_tip_lift) >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;

    bone = m_anm_model.data.bones;
    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;

    m_body_pitch = -bone->rot_y;
    m_body_yaw = bone->rot_x;
    m_body_roll = (bone->rot_z - DEG(90));

    if (m_is_king != 0) {
        tilt_sin = FX_SinIdx((unsigned short)m_angle.x >> 4);
        lean = tilt_sin * BTN_KING_LEAN;
        shadow_rad = tilt_sin * BTN_KING_SHADOW_TILT + FX32_CONST(200);
    } else {
        tilt_sin = FX_SinIdx((unsigned short)m_angle.x >> 4);
        lean = tilt_sin * BTN_SMALL_LEAN;
        shadow_rad = tilt_sin * BTN_SMALL_SHADOW_TILT + FX32_CONST(100);
    }

    pos.x += FX_MUL(lean, FX_SinIdx((unsigned short)m_angle.y >> 4));
    pos.z += FX_MUL(lean, FX_CosIdx((unsigned short)m_angle.y >> 4));

    ::vec3_asr(&asr, &pos, BTN_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, asr.x, asr.y, asr.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, (m_angle.y + m_body_yaw));

    m_shadow_matrix = g_scratch_mtx;

    if (m_should_render == 0)
        return;

    if (m_is_king != 0) {
        drop_shadow_scale_xyz(
                m_shadow_model,
                m_shadow_matrix,
                FX32_CONST(460),
                FX32_CONST(400),
                shadow_rad,
                BTN_SHADOW_ALPHA
        );
    } else {
        drop_shadow_scale_xyz(
                m_shadow_model,
                m_shadow_matrix,
                FX32_CONST(240),
                FX32_CONST(400),
                shadow_rad,
                BTN_SHADOW_ALPHA
        );
    }
    return;
}

void daBtn_c::update_clsn_matrix()
{
    s16 a = (m_angle.x + m_body_pitch);
    int s;
    u8 n = m_is_king;
    int off;

    if (a < 0)
        a *= -1;
    s = (s16)(DEG(90) - a);

    if (n) {
        if (m_state == STATE_WAITING)
            s = s / BTN_MESH_TILT_DIV_WAITING + FX32_ONE;
        else
            s = s / BTN_MESH_TILT_DIV_KING + FX32_ONE;
    } else {
        s = s / BTN_MESH_TILT_DIV_SMALL;
        s = s + FX32_ONE;
    }

    off = (n + 1) * ((s - FX32_ONE) * BTN_MESH_SHIFT_SCALE);
    m_mesh_matrix = m_anm_model.mat4x3;

    matrix4_x3_apply_in_place_to_rotation_y(&m_mesh_matrix, m_body_yaw);
    if (m_state != STATE_WALKING && m_state != STATE_TURNING_BACK) {
        matrix4_x3_apply_in_place_to_rotation_x(&m_mesh_matrix, m_body_pitch);
        matrix4_x3_apply_in_place_to_rotation_z(&m_mesh_matrix, (m_body_roll >> 1));
    }
    matrix4_x3_apply_in_place_to_scale(&m_mesh_matrix, FX32_CONST(1.0), s, FX32_CONST(1.0));

    m_mesh_matrix.t.x = m_pos.x;
    m_mesh_matrix.t.y = m_pos.y + m_tip_lift - off;
    m_mesh_matrix.t.z = m_pos.z;

    m_moving_mesh_collider.transform(m_mesh_matrix, m_body_yaw);
}

void daBtn_c::track_nearest_players()
{
    s16 min_angle;
    int min_dist, min_dist2;
    int dist;
    int i;
    s16 angle;
    FxVec3 v;

    m_target_angle = m_prev_angle.y;
    min_angle = m_prev_angle.y;
    min_dist2 = BTN_DIST_NONE;
    min_dist = BTN_DIST_NONE;
    for (i = 0; i < BTN_NUM_PLAYERS; i++) {
        daPly_c* player = m_players[i];
        const FxVec3* p;
        if (player == 0)
            continue;
        p = &player->m_pos;
        v.x = p->x;
        v.y = p->y;
        v.z = p->z;
        dist = ::vec3_horz_dist(&m_pos, &v);
        angle = ::vec3_horz_angle(&m_pos, &v);
        if (dist < min_dist) {
            m_nearest_player = i;
            min_dist = dist;
            min_angle = angle;
        }
        if (get_subtraction(angle, m_prev_angle.y) < DEG(45)) {
            if (dist < min_dist2) {
                min_dist2 = dist;
                m_front_player = i;
            }
        }
    }
    m_nearest_dist = min_dist;
    m_front_dist = min_dist2;
    m_target_angle = min_angle;
}

void daBtn_c::on_hit_by_mega_char(daPly_c& player)
{
    if (m_is_king != 0)
        return;
    if (m_death_state == ENEMY_DEATH_INVINCIBLE_CHAR)
        return;
    player.inc_mega_kill_count();
    play_bank3_sound_at_position(NCS_SE_SCT_HIT_LARGE, &m_cam_space_pos);
    FxVec3 pos;
    btn_get_body_center(&pos, this);
    FxVec3 dust;
    pos.y = pos.y + FX32_CONST(40);
    dust.x = pos.x;
    dust.y = pos.y;
    dust.z = pos.z;
    poof_dust_at(dust);
    ParticleFx::EffectSystem::new_simple(PTCL_WHOMP_DEFEAT, pos.x, pos.y, pos.z);
    mark_for_destruction();
    if (m_moving_mesh_collider.is_enabled() != 0)
        m_moving_mesh_collider.disable();
}

extern "C" void btn_get_body_center(FxVec3* out, daBtn_c* self)
{
    out->x = self->m_pos.x;
    out->y = self->m_pos.y;
    out->z = self->m_pos.z;
    {
        int m;
        int d;
        if (self->m_is_king) {
            m = FX_SinIdx((unsigned short)self->m_angle.x >> 4) * BTN_KING_LEAN;
        } else {
            m = FX_SinIdx((unsigned short)self->m_angle.x >> 4) * 0xc8;
        }
        out->x = out->x + FX_MUL(m, FX_SinIdx((unsigned short)self->m_angle.y >> 4));
        d = self->on_aimed_at_with_egg();
        {
            out->y += d;
            out->z = out->z + FX_MUL(m, FX_CosIdx((unsigned short)self->m_angle.y >> 4));
        }
    }
}

int daBtn_c::push_nearest_player()
{
    int v[6];
    int dist, raw_angle, idx, horiz, hs, idx2, nx, nz;
    daPly_c* player;
    s32* p;
    s16 cos_ang, sinv, sin2, cos2;
    int a0, angle_b, angle_c, raw, ang;
    player = m_players[m_nearest_player];
    p = &player->m_pos.x;
    v[0] = p[0];
    v[1] = p[1];
    v[2] = p[2];
    if (v[1] > m_pos.y)
        return 0;
    dist = ::vec3_horz_dist((const ::FxVec3*)v, &m_pos);
    a0 = m_angle.y;
    angle_b = m_body_yaw;
    angle_c = m_target_angle;
    raw = (a0 + angle_b) << 16;
    ang = angle_c + (raw >> 16);
    raw_angle = raw >> 16;
    cos_ang = FX_CosIdx((u16)(s16)ang >> 4);
    horiz = FX_MUL(dist, cos_ang);
    if (horiz < 0)
        horiz = -horiz;
    if (horiz <= FX32_CONST(60)) {
        sinv = FX_SinIdx((u16)(s16)ang >> 4);
        hs = FX_MUL(dist, sinv);
        if (hs < 0)
            hs = -hs;
        if (hs <= FX32_CONST(225)) {
            int vel_x, vel_y, vel_z;
            int i;
            sin2 = FX_SinIdx((u16)raw_angle >> 4);
            cos2 = FX_CosIdx((u16)raw_angle >> 4);
            vel_x = v[0];
            vel_y = v[1];
            vel_z = v[2];
            nx = sin2 * BTN_PUSH_DIST + vel_x;
            nz = cos2 * BTN_PUSH_DIST + vel_z;
            i = m_nearest_player;
            player = m_players[i];
            player->m_pos.x = nx;
            player->m_pos.y = vel_y;
            player->m_pos.z = nz;
            return 1;
        }
    }
    return 0;
}

s32 daBtn_c::on_aimed_at_with_egg()
{
    int idx;
    if (m_is_king != 0) {
        idx = ((unsigned short)m_angle.x >> 4);
        return FX_CosIdx(idx) * BTN_KING_BODY_TILT + FX32_CONST(75);
    }
    idx = ((unsigned short)m_angle.x >> 4);
    return FX_CosIdx(idx) * BTN_SMALL_BODY_TILT + FX32_CONST(36);
}

FxVec3 daBtn_c::on_aimed_at_with_egg_return_vec()
{
    return vecret::btn_get_body_center(this);
}

int daBtn_c::enable_clsn_near_egg()
{
    FxVec3 v;

    if (m_should_render == 0)
        return 0;

    dActor_c* closest = closest_with_actor_id(ACTOR_YOSHI_EGG);
    if (closest) {
        v.x = m_pos.x;
        v.y = m_pos.y;
        v.z = m_pos.z;
        v.y = v.y + on_aimed_at_with_egg();
        int dist = ::vec3_dist(&v, &closest->m_pos);
        if (dist < (m_clip_radius << 3)) {
            if (!m_moving_mesh_collider.is_enabled())
                m_moving_mesh_collider.enable_for(this);
            return 1;
        }
    }
    return 0;
}

inline s32 daBtn_c::get_state() const
{
    return m_state;
}

void daBtn_c::on_hit_by_egg(dActor_c* other)
{
    FxVec3 v;
    s16 sinv, cos_ang;
    int ang;

    {
        int* q = &other->m_prev_pos.x;
        v.x = q[0];
        v.y = q[1];
        v.z = q[2];
    }

    sinv = FX_SinIdx((u16)other->m_prev_angle.y >> 4);
    cos_ang = FX_CosIdx(other->m_prev_angle.y >> 4);
    v.x = v.x - sinv * BTN_APPROACH_DIST;
    v.z = v.z - cos_ang * BTN_APPROACH_DIST;

    ang = ::vec3_horz_angle(&m_pos, &v);

    if (angle_delta(ang, (s16)(m_angle.y + m_body_yaw)) < DEG(84.375)) {
        int r1 = m_state;
        if (!(r1 == STATE_WALKING || r1 == STATE_KING_WALKING || r1 == STATE_TURNING_BACK
              || r1 == STATE_WOBBLING)) {
            if (r1 != STATE_WAITING)
                return;
            if (m_is_king != 0) {
                if (m_sub_state != LIE_STEP_IDLE)
                    return;
            }
        }
        if (m_state != STATE_WOBBLING) {
            m_resume_state = get_state();
            m_saved_state_timer = m_state_timer;
            m_saved_sub_state = m_sub_state;
        }
        m_wobble_timer = BTN_WOBBLE_FRAMES;
        m_horz_speed = 0;
        m_state = STATE_WOBBLING;
        m_resume_pending = 1;
        return;
    }

    if (angle_delta(ang, (s16)(m_angle.y + m_body_yaw)) <= DEG(95.625))
        return;

    {
        int r1 = m_state;
        if (!(r1 == STATE_WALKING || r1 == STATE_KING_WALKING || r1 == STATE_TURNING_BACK
              || r1 == STATE_WOBBLING)) {
            if (r1 != STATE_WAITING)
                return;
            if (m_is_king != 0) {
                if (m_sub_state != LIE_STEP_IDLE)
                    return;
            }
        }
        if (m_state != STATE_WOBBLING) {
            m_resume_state = get_state();
            m_saved_state_timer = m_state_timer;
            m_saved_sub_state = m_sub_state;
        }
        {
            FxVec3 pos;
            int* q = &other->m_pos.x;
            pos.x = q[0];
            pos.y = q[1];
            pos.z = q[2];
            spawn_coins(pos, 1, 0, 0);
        }
        m_horz_speed = 0;
        m_anm_model.set_anim(
                (BCAFile*)s_battan_animation_files[m_is_king * BATTAN_NUM_ANIMS]->file_ptr,
                ANIM_PLAY_ONCE,
                FX32_ONE,
                0
        );
        m_anm_model.speed = FX32_CONST(4);
        m_state = STATE_KNOCKED_OVER;
        m_resume_pending = 1;
        return;
    }
}
