enum DaMipCAssetId {
    ASSET_MIP_BMD = 0x03a4,
    ASSET_MIP_HOLD_BCA = 0x03a5,
    ASSET_MIP_RUN_BCA = 0x03a6,
    ASSET_MIP_RUN_ED_BCA = 0x03a7,
    ASSET_MIP_RUN_ST_BCA = 0x03a8,
    ASSET_MIP_WAIT_BCA = 0x03a9,
    ASSET_MIP_KEY_BMD = 0x0452
};

#include "game/actors/npc/mips.h"
#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "engine/path/path_cursor.h"
#include "menu/message/message_decls.h"
#include "menu/message/message_screen.h"
#include "engine/save/save_file.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/actors/item/rabbit_key.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"
#include "game/player/player_dialog_ids.h"

#define MIP_MSG_TALK 0x139
#define MIP_MSG_TALK_KEY_RABBIT 0x13d
#define MIP_MSG_TALK_ALT_VOICE 0x13a
#define MIP_MSG_EATEN_NEW 0x11e
#define MIP_MSG_EATEN_NEW_ALT_VOICE 0x126
#define MIP_MSG_EATEN_AGAIN 0x122
#define MIP_MSG_EATEN_AGAIN_ALT_VOICE 0x12a
#define MIP_MSG_EATEN_GLOWING 0x144
#define MIP_MSG_EATEN_GLOWING_LAST 0x145
#define MIP_MSG_EATEN_KEY_RABBIT 0x13b
#define MIP_MIRROR_AREA_ID 3
#define MIP_TALK_STATE_DROPPED 2
#define MIP_CATCH_STATE_CAUGHT 2
#define MIP_OPACITY_FULL 0xff

#define MIP_COLOR_VARIANT_GLOWING 5
#define MIP_MAX_GLOWING_RABBITS 8
#define MIP_KEY_RABBIT_ID 7
#define MIP_PARAM_RABBIT_ID_MASK 0xf00
#define MIP_PARAM_RABBIT_ID_SHIFT 8
#define MIP_PARAM_CHARACTER_MASK 0xf000
#define MIP_PARAM_CHARACTER_SHIFT 0xc

#define MIP_MSG_STATE_CAUGHT_MAIN_BASE 0x11b
#define MIP_MSG_STATE_CAUGHT_MAIN_BASE_2 0x123
#define MIP_MSG_STATE_CAUGHT_MAIN 0x12b
#define MIP_MSG_STATE_CAUGHT_MAIN_2 0x12c
#define MIP_MSG_STATE_CAUGHT_MAIN_BASE_3 0x11f
#define MIP_MSG_STATE_CAUGHT_MAIN_BASE_4 0x127
#define MIP_MSG_STATE_CAUGHT_MAIN_3 0x143
#define MIP_MSG_STATE_CAUGHT_MAIN_4 0x142
#define MIP_MSG_STATE_CAUGHT_MAIN_5 0x12d
#define MIP_MSG_STATE_CAUGHT_MAIN_6 0x12e
#define MIP_MSG_STATE_CAUGHT_MAIN_7 0x147
#define MIP_MSG_STATE_CAUGHT_MAIN_8 0x146
#define MIP_MSG_STATE_CAUGHT_MAIN_9 0x13c

#define MIP_STATE_IDLE_MAIN_STATE_TIMER_FRAMES 30
#define MIP_BEHAVIOR_SPIT_OUT_TIMER_FRAMES_LIMIT 5
#define MIP_BEHAVIOR_EATEN_TIMER_FRAMES_LIMIT 150

#define MIP_PATH_ID_PARAM_MASK 0xff

#define MIP_MSG_STATE_SAVE_TALK_MAIN 0x148

#define MIP_VOLUME_DUCKED_JINGLE 18

#define MIP_POS_SHIFT 3

#define MIP_SHADOW_ALPHA 15

#define MIP_MUSIC_FADE_DUCK 0x15ccc
#define MIP_MUSIC_FADE_RESTORE 0x7444
#define MIP_MUSIC_FADE_OUT 0x8777
#define MIP_RABBIT_ID_ALT_VOICE 6
#define MIP_ID_UNSET 0xff
#define MIP_SAVE_CHOICE_DECLINE 2
#define MIP_SAVE_STEP_ASK 0
#define MIP_SAVE_STEP_CHOOSE 1
#define MIP_SAVE_STEP_WAIT_SAVED 2
#define MIP_GLOW_KEY_PARAM 0x4d
#define MIP_NUM_PATH_NODES_TRACKED 2
#define MIP_CARRY_WARIO_ROWS 2
#define MIP_CARRY_INDEX_MASK 0xff
#define MIP_IDLE_RAND_MASK 0x1f
#define MIP_IDLE_HEADING_BIAS 0x1800
#define MIP_IDLE_HEADING_RAND_MASK 3
#define MIP_MIRROR_FLAG_BACK 0x80
#define MIP_MIRROR_FLAG_FRONT 0x40
#define MIP_GLOW_ODDS_HIGH_YOSHI 0xf
#define MIP_GLOW_ODDS_HIGH 7
#define MIP_GLOW_ODDS_LOW_YOSHI 0x1f
#define MIP_GLOW_ODDS_LOW 0xf
#define MIP_STARS_GLOW_TIER_HIGH 81
#define MIP_STARS_GLOW_TIER_LOW 40
#define MIP_GLOW_PARTICLE 0x10d

#define CAUGHT_STEP_MESSAGE 0
#define CAUGHT_STEP_WAIT_TALK_END 1

#define FLEE_STEP_RUN 0
#define FLEE_STEP_JUMP_OFF_WALL 1

#define IDLE_STEP_WAIT 0
#define IDLE_STEP_RUN_START 1
#define IDLE_STEP_RUN 2
#define IDLE_STEP_RUN_END 3

#define MIP_NO_CHARACTER 0xf

#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191
#define ACTOR_OBJ_MIP_KEY 229

int clps_is_water(int*);

extern "C" int angle_delta(int, int);
extern "C" void MTX_Concat33(void*, void*, void*);
u8 count_stars(void);
extern "C" int is_rabbit_caught(int, int);
void mark_glowing_rabbit_found(void);
void play_bank3_sound_at_position(unsigned int id, const FxVec3* pos);
typedef int (daMip_c::*da_mip_c_state_fn)();

struct MipStatePair {
    da_mip_c_state_fn a, b;
};

extern ModelFileRef g_mip_key_model_file;
extern ModelFileRef g_mip_model_file;
extern AnimationFileRef g_mip_hold_animation_file;
extern AnimationFileRef g_mip_run_animation_file;
extern AnimationFileRef g_mip_run_ed_animation_file;
extern AnimationFileRef g_mip_run_st_animation_file;
extern AnimationFileRef g_mip_wait_animation_file;
extern FxVec3 s_mip_carry_offsets[4];
extern MipStatePair s_mip_idle_state;
extern MipStatePair s_startle_state;
extern MipStatePair s_flee_state;
extern MipStatePair s_rest_state;
extern MipStatePair s_caught_state;
extern MipStatePair s_released_state;
extern MipStatePair s_mip_talk_state;
extern MipStatePair s_save_talk_state;
extern da_mip_c_state_fn s_state_idle_init_pmf;
extern da_mip_c_state_fn s_state_idle_main_pmf;
extern da_mip_c_state_fn s_state_startle_init_pmf;
extern da_mip_c_state_fn s_state_startle_main_pmf;
extern da_mip_c_state_fn s_state_flee_init_pmf;
extern da_mip_c_state_fn s_state_flee_main_pmf;
extern da_mip_c_state_fn s_state_rest_init_pmf;
extern da_mip_c_state_fn s_state_rest_main_pmf;
extern da_mip_c_state_fn s_state_caught_init_pmf;
extern da_mip_c_state_fn s_state_caught_main_pmf;
extern da_mip_c_state_fn s_state_released_init_pmf;
extern da_mip_c_state_fn s_state_released_main_pmf;
extern da_mip_c_state_fn s_mip_state_talk_init_pmf;
extern da_mip_c_state_fn s_mip_state_talk_main_pmf;
extern da_mip_c_state_fn s_state_save_talk_init_pmf;
extern da_mip_c_state_fn s_state_save_talk_main_pmf;
extern int s_glowing_rabbits_found;

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

static inline int is_flag_set(dActor_c* actor, u32 flag)
{
    return (actor->m_flags & flag) != 0;
}

static inline int is_bit_set(u32 flags, u32 bit)
{
    return (flags & bit) != 0;
}

#pragma defer_codegen off

daMip_c::~daMip_c()
{ }

int daMip_c::test_water_below()
{
    dBgCh_Gnd rg;
    rg.start_detecting_water();
    FxVec3 v(m_pos.x, m_pos.y + FX32_CONST(200), m_pos.z);
    rg.set_obj_and_pos(v, this);
    if (rg.detect_clsn()) {
        m_floor_y = rg.clsn_y;
        if (clps_is_water((int*)&rg.surface))
            return 1;
    }
    return 0;
}

void daMip_c::update_grab()
{
    extern MipStatePair s_caught_state;
    extern MipStatePair s_released_state;

    unsigned int id = md_cc_ac_c.other_owner;
    if (id == 0)
        return;
    daPly_c* o = static_cast<daPly_c*>(dActor_c::find_with_id(id));
    if (o == 0)
        return;
    if (!is_player_actor(o))
        return;
    if ((md_cc_ac_c.hit_flags & DCC_GRAB) == 0)
        return;
    if (o->try_grab(*this) == 0)
        return;
    m_talking_player = o;
    md_cc_ac_c.flags |= DCC_CHAR_MOVEMENT;
    if (m_catch_state == 0) {
        set_state(&s_caught_state);
    } else {
        set_state(&s_released_state);
    }
}

int daMip_c::state_save_talk_main()
{
    extern unsigned char g_msg_choice_result;
    extern unsigned char g_msg_box_open;
    extern MipStatePair s_released_state;

    daPly_c* player = m_save_talk_player;
    FxVec3 vec;
    unsigned char gb;
    int state;

    m_target_ang_y = vec3_horz_angle(&m_pos, &player->m_pos);
    approach_angle(&m_prev_angle.y, m_target_ang_y, 1, DEG(7.03125), DEG(7.03125));

    gb = g_msg_choice_result;
    vec = m_pos;
    vec.y += FX32_CONST(60);

    state = m_action_step;
    switch (state) {
        case MIP_SAVE_STEP_ASK:
            if (player->show_message(*this, MIP_MSG_STATE_SAVE_TALK_MAIN, &vec, 0, 0)) {
                sound_play_bank2_2_d(NCS_SE_SYS_SMALL_HAPPY);
                m_action_step++;
            }
            break;
        case MIP_SAVE_STEP_CHOOSE:
            if (g_msg_box_open == 0) {
                if (gb == 1) {
                    sound_play_bank2_2_d(NCS_SE_SYS_QUIT_WITH_SAVE);
                    DialogMessage::display_saving(MSG_SAVING);
                    m_action_step++;
                } else if (gb == MIP_SAVE_CHOICE_DECLINE) {
                    sound_play_bank2_2_d(NCS_SE_SYS_MENU_DECIDE);
                    player->m_state_flags &= ~PLAYER_SF_HELD_BY_MESSAGE;
                    DialogMessage::end_talk();
                    set_state(&s_released_state);
                }
            }
            break;
        case MIP_SAVE_STEP_WAIT_SAVED:
            if (g_msg_box_open == 0) {
                player->m_state_flags &= ~PLAYER_SF_HELD_BY_MESSAGE;
                DialogMessage::end_talk();
                set_state(&s_released_state);
            }
            break;
    }
    return 1;
}

int daMip_c::state_save_talk_init()
{
    extern AnimationFileRef g_mip_wait_animation_file;

    m_action_step = 0;
    mark_glowing_rabbit_found();
    m_anm_model.set_anim((BCAFile*)g_mip_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daMip_c::state_talk_main()
{
    extern MipStatePair s_released_state;

    daPly_c* player;
    FxVec3 pos;
    FxVec3 pp;
    s16 angle;
    unsigned int id;

    player = m_save_talk_player;
    const FxVec3& player_pos = player->m_pos;
    pos = m_pos;
    pp = player_pos;
    angle = vec3_horz_angle(&m_pos, &pp);

    id = MIP_MSG_TALK;
    switch (player->get_talk_state()) {
        case PLAYER_TALK_STARTING:
            pos.y = pos.y + FX32_CONST(70);
            if (m_rabbit_id == MIP_KEY_RABBIT_ID) {
                id = MIP_MSG_TALK_KEY_RABBIT;
            }
            if (m_rabbit_id == MIP_RABBIT_ID_ALT_VOICE) {
                id = MIP_MSG_TALK_ALT_VOICE;
            }
            if (approach_linear(m_prev_angle.y, angle, DEG(11.25))) {
                if (Audio::play_sub(
                            NCS_BGM_USAGI_0,
                            MIP_VOLUME_DUCKED_JINGLE,
                            SOUND_VOLUME_MAX,
                            MIP_MUSIC_FADE_DUCK,
                            0
                    )) {
                    DialogMessage::prepare_talk();
                    player->show_message(*this, id, &pos, 0, 0);
                }
            }
            break;
        case PLAYER_TALK_ACTIVE:
            break;
        default:
            if (Audio::play_sub(NCS_BGM_USAGI_0, SOUND_VOLUME_MAX, 0, MIP_MUSIC_FADE_RESTORE, 0)) {
                DialogMessage::end_talk();
                set_state(&s_released_state);
            }
            break;
    }
    return 1;
}

int daMip_c::state_talk_init()
{
    m_action_step = 0;
    return 1;
}

int daMip_c::state_released_main()
{
    extern MipStatePair s_mip_talk_state;

    unsigned short h;
    daPly_c* o;
    daPly_c* cp;
    int a;
    int flags;
    daPly_c* obj;

    obj = m_talking_player;
    if (obj != 0) {
        flags = m_flags;

        a = (flags & ACTOR_FLAG_THROWN) != 0;
        if (a || is_bit_set(flags, ACTOR_FLAG_DROPPED)) {
            if (a && obj != 0)
                m_prev_angle.y = obj->m_angle.y;
            md_cc_ac_c.flags = md_cc_ac_c.flags & ~DCC_CHAR_MOVEMENT;
            m_talking_player = 0;
        }
        if (!is_flag_set(this, ACTOR_FLAG_HELD))
            m_talking_player = 0;
        obj = m_talking_player;
        if (obj != 0) {
            if (obj->m_is_underwater != 0) {
                m_talking_player = 0;
            }
        }
    }

    cp = closest_player();
    if (cp != 0) {
        h = cp->m_state_flags;
        h = (unsigned short)(h & PLAYER_SF_HELD_BY_MESSAGE);
        if (h != 0)
            return 1;
    }

    if ((md_cc_ac_c.hit_flags & DCC_TOUCHED) != 0) {
        o = static_cast<daPly_c*>(dActor_c::find_with_id(md_cc_ac_c.other_owner));
        if (o != 0) {
            if (is_player_actor(o)) {
                m_save_talk_player = o;
                o = m_save_talk_player;
                if (o->start_talk(*this, 0) != 0) {
                    set_state(&s_mip_talk_state);
                }
            }
        }
    }

    return 1;
}

int daMip_c::state_released_init()
{
    extern AnimationFileRef g_mip_wait_animation_file;

    m_vert_accel = -FX32_CONST(1.0);
    m_catch_state = 1;
    md_cc_ac_c.vuln_flags &= ~DCC_GRAB;
    md_cc_ac_c.flags |= DCC_TOUCH;
    md_cc_ac_c.radius = FX32_CONST(120);
    md_cc_ac_c.vuln_flags &= ~DCC_YOSHI_TONGUE;
    m_anm_model.set_anim((BCAFile*)g_mip_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daMip_c::state_caught_main()
{
    extern MipStatePair s_mip_idle_state;
    extern MipStatePair s_released_state;
    extern MipStatePair s_save_talk_state;
    extern u8 g_msg_box_open;
    extern u8 g_msg_state;

    daPly_c* pl;
    FxVec3 pv;
    FxVec3 pos;
    FxVec3 pos7;
    FxVec3 pos_r;
    int soundId;
    int msg;

    pl = m_talking_player;
    if (pl == 0) {
        set_state(&s_mip_idle_state);
        return 1;
    }

    if (m_action_step == CAUGHT_STEP_MESSAGE) {
        {
            const FxVec3& player_pos = pl->m_pos;
            pv = player_pos;
        }

        if (m_catch_state != 0) {
            s16 ang = vec3_horz_angle(&m_pos, &pv);
            approach_linear(m_prev_angle.y, ang, DEG(11.25));
            if (angle_delta(m_prev_angle.y, ang) > DEG(2.8125))
                return 1;
        }

        if ((is_flag_set(this, ACTOR_FLAG_CARRIED) || m_catch_state == MIP_CATCH_STATE_CAUGHT)
            && pl->start_talk(*this, 1) != 0) {
            pos = m_pos;
            soundId = 0;

            if (m_rabbit_id != MIP_KEY_RABBIT_ID) {
                if (is_rabbit_caught(m_rabbit_id, pl->create_param) == 0) {
                    if (pl->create_param != PLAYER_CHAR_YOSHI) {
                        DialogMessage::prepare_talk();
                        Audio::play_sub(
                                NCS_BGM_USAGI_1,
                                MIP_VOLUME_DUCKED_JINGLE,
                                SOUND_VOLUME_MAX,
                                MIP_MUSIC_FADE_DUCK,
                                false
                        );
                        if (m_rabbit_id != MIP_RABBIT_ID_ALT_VOICE) {
                            msg = (s16)((s32)pl->create_param + MIP_MSG_STATE_CAUGHT_MAIN_BASE);
                            soundId = NCS_SE_SCT_USAGI_1_CAUGHT;
                        } else {
                            msg = (s16)((s32)pl->create_param + MIP_MSG_STATE_CAUGHT_MAIN_BASE_2);
                            soundId = NCS_SE_SCT_USAGI_0_CAUGHT;
                        }
                    } else {
                        if (m_rabbit_id != MIP_RABBIT_ID_ALT_VOICE)
                            msg = MIP_MSG_STATE_CAUGHT_MAIN;
                        else
                            msg = MIP_MSG_STATE_CAUGHT_MAIN_2;
                    }
                } else {
                    if (pl->create_param != PLAYER_CHAR_YOSHI) {
                        DialogMessage::prepare_talk();
                        if (m_is_glowing == 0) {
                            Audio::play_sub(
                                    NCS_BGM_USAGI_0,
                                    MIP_VOLUME_DUCKED_JINGLE,
                                    SOUND_VOLUME_MAX,
                                    MIP_MUSIC_FADE_DUCK,
                                    false
                            );
                            if (m_rabbit_id != MIP_RABBIT_ID_ALT_VOICE) {
                                msg = (s16)((s32)pl->create_param + MIP_MSG_STATE_CAUGHT_MAIN_BASE_3);
                                soundId = NCS_SE_SCT_USAGI_1_CAUGHT;
                            } else {
                                msg = (s16)((s32)pl->create_param + MIP_MSG_STATE_CAUGHT_MAIN_BASE_4);
                                soundId = NCS_SE_SCT_USAGI_0_CAUGHT;
                            }
                        } else {
                            Audio::play_sub(
                                    NCS_BGM_USAGI_1,
                                    MIP_VOLUME_DUCKED_JINGLE,
                                    SOUND_VOLUME_MAX,
                                    MIP_MUSIC_FADE_DUCK,
                                    false
                            );
                            if (SaveImage::num_glowing_rabbits_found() == MIP_MAX_GLOWING_RABBITS - 1) {
                                msg = MIP_MSG_STATE_CAUGHT_MAIN_3;
                                soundId = NCS_SE_SCT_USAGI_0_EATEN;
                            } else {
                                soundId = NCS_SE_SCT_USAGI_1_EATEN;
                                msg = MIP_MSG_STATE_CAUGHT_MAIN_4;
                            }
                        }
                    } else {
                        if (m_is_glowing == 0) {
                            if (m_rabbit_id != MIP_RABBIT_ID_ALT_VOICE)
                                msg = MIP_MSG_STATE_CAUGHT_MAIN_5;
                            else
                                msg = MIP_MSG_STATE_CAUGHT_MAIN_6;
                        } else {
                            if (SaveImage::num_glowing_rabbits_found() == MIP_MAX_GLOWING_RABBITS - 1)
                                msg = MIP_MSG_STATE_CAUGHT_MAIN_7;
                            else
                                msg = MIP_MSG_STATE_CAUGHT_MAIN_8;
                        }
                    }
                }
            } else {
                msg = MIP_MSG_STATE_CAUGHT_MAIN_9;
            }

            pos.y += FX32_CONST(100);
            if (pl->show_message(*this, msg, &pos, 0, 0) == 1) {
                m_action_step = CAUGHT_STEP_WAIT_TALK_END;
                if (soundId != 0)
                    play_bank3_sound_at_position(soundId, &m_cam_space_pos);
            }
            return 1;
        }
    }

    if (m_action_step != CAUGHT_STEP_WAIT_TALK_END)
        return 1;

    if (pl->get_talk_state() != PLAYER_TALK_NONE) {
        if (g_msg_box_open != 0 && g_msg_state == MSG_STATE_CLOSED
            && (m_rabbit_id == MIP_KEY_RABBIT_ID || is_rabbit_caught(m_rabbit_id, pl->create_param) == 0
                || m_is_glowing != 0)) {
            Audio::play_sub(NCS_BGM_USAGI_1, MIP_VOLUME_DUCKED_JINGLE, 0, MIP_MUSIC_FADE_OUT, false);
        }
        return 1;
    }

    pl->drop_actor();
    md_cc_ac_c.flags = md_cc_ac_c.flags & ~DCC_CHAR_MOVEMENT;
    m_horz_speed = 0;

    if (m_rabbit_id == MIP_KEY_RABBIT_ID) {
        pos7 = m_pos;
        pos7.y += FX32_CONST(50);
        {
            dActor_c* spawned
                    = dActor_c::spawn(ACTOR_OBJ_MIP_KEY, m_rabbit_id, pos7, &m_angle, m_area_id, -1);
            if (spawned != 0)
                ((daObj_Mip_Key_c*)spawned)->m_mip_unique_id = unique_id;
        }
        sound_play_bank2_2_d(NCS_SE_SYS_SMALL_HAPPY);
        m_talk_state = 0;
        m_talking_player = 0;
        set_state(&s_released_state);
        return 1;
    }

    if (is_rabbit_caught(m_rabbit_id, pl->create_param) == 0
        || (m_is_glowing != 0 && SaveImage::num_glowing_rabbits_found() == MIP_MAX_GLOWING_RABBITS - 1)) {
        pos_r = m_pos;
        {
            u32 param = m_rabbit_id;
            if (m_is_glowing != 0) {
                param = MIP_GLOW_KEY_PARAM;
                mark_glowing_rabbit_found();
            }
            pos_r.y += FX32_CONST(50);
            {
                dActor_c* spawned = dActor_c::spawn(ACTOR_OBJ_MIP_KEY, param, pos_r, 0, m_area_id, -1);
                if (spawned != 0)
                    ((daObj_Mip_Key_c*)spawned)->m_mip_unique_id = unique_id;
            }
            sound_play_bank2_2_d(NCS_SE_SYS_SMALL_HAPPY);
            m_talk_state = 0;
            pl->m_state_flags |= PLAYER_SF_HELD_BY_MESSAGE;
        }
    } else {
        if (m_talk_state == MIP_TALK_STATE_DROPPED) {
            pl->m_state_flags &= ~PLAYER_SF_HELD_BY_MESSAGE;
            m_talk_state = 0;
        }
        if (m_is_glowing == 0) {
            Audio::play_sub(NCS_BGM_USAGI_0, SOUND_VOLUME_MAX, 0, MIP_MUSIC_FADE_RESTORE, 0);
            DialogMessage::end_talk();
        }
    }

    m_talking_player = 0;

    if (m_is_glowing == 0 || SaveImage::num_glowing_rabbits_found() == MIP_MAX_GLOWING_RABBITS) {
        set_state(&s_released_state);
    } else {
        pl->m_state_flags |= PLAYER_SF_HELD_BY_MESSAGE;
        m_save_talk_player = pl;
        set_state(&s_save_talk_state);
    }
    return 1;
}

int daMip_c::state_caught_init()
{
    extern AnimationFileRef g_mip_hold_animation_file;

    m_action_step = CAUGHT_STEP_MESSAGE;
    m_horz_speed = 0;
    md_cc_ac_c.radius = FX32_CONST(40);
    m_anm_model.set_anim((BCAFile*)g_mip_hold_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daMip_c::state_rest_main()
{
    extern MipStatePair s_mip_idle_state;

    if (m_anm_model.finished() != 0) {
        set_state(&s_mip_idle_state);
    }
    return 1;
}

int daMip_c::state_rest_init()
{
    extern AnimationFileRef g_mip_run_ed_animation_file;

    m_anm_model.set_anim((BCAFile*)g_mip_run_ed_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    return 1;
}

int daMip_c::state_flee_main()
{
    extern MipStatePair s_rest_state;

    daPly_c* pl;
    s32 len;
    s32 lim;
    s16 ang;
    int idx;
    int ysave;
    pl = closest_player();
    if (pl != 0) {
        VecFx32 v = pl->m_pos;
        if (vec3_dist(&m_pos, &v) > FX32_CONST(1200)) {
            set_state(&s_rest_state);
            return 1;
        }
    }
    {
        u16 t = m_anm_model.curr_frame >> 12;
        if (t == 0) {
            if (test_water_below() == 1) {
                play_bank3_sound_at_position(NCS_SE_SCT_USA_JUMP_W, &m_cam_space_pos);
                ParticleFx::EffectSystem::new_splash(m_pos.x, m_floor_y + FX32_CONST(3), m_pos.z);
            } else {
                play_bank3_sound_at_position(NCS_SE_SCT_USA_JUMP_F, &m_cam_space_pos);
            }
        }
    }

    if (test_water_below() == 1) {
        FxVec3 pos;
        s32 z = m_pos.z;
        s32 y = m_floor_y + FX32_CONST(3);
        s32 x = m_pos.x;
        pos.x = x;
        pos.y = y;
        pos.z = z;
        m_dust_particle = ParticleFx::EffectSystem::new_fit_water(
                m_dust_particle, PTCL_WATER_SURFACE_MOVE, pos.x, pos.y, z, 0
        );
    }

    PathRef pathptr;
    FxVec3 node;
    FxVec3 node2;
    FxVec3 delta;
    FxVec3 scaled;
    pathptr.from_id(mPathId);
    pathptr.get_node(node, m_path_node_index);
    ang = vec3_horz_angle(&m_pos, &node);
    approach_angle(&m_prev_angle.y, ang, 1, DEG(22.5), DEG(22.5));
    idx = m_path_node_index + m_path_dir;
    if (idx < 0) {
        idx = m_num_path_nodes - 1;
    }
    if (idx >= m_num_path_nodes) {
        idx = 0;
    }
    pathptr.get_node(node2, idx);
    lim = FX32_CONST(38);
    if (m_rabbit_id == MIP_KEY_RABBIT_ID) {
        lim = lim >> 1;
    }
    {
        s32 y = m_pos.y;
        node.y = y;
        vec3_sub(&delta, &m_pos, &node);
        len = VEC_Mag(&delta);
    }
    if ((len == 0) || (len <= lim)) {
        m_pos = node;
        m_path_node_index += m_path_dir;
        if (m_path_node_index >= m_num_path_nodes) {
            m_path_node_index = 0;
        }
        if (m_path_node_index < 0) {
            m_path_node_index = m_num_path_nodes - 1;
        }
    } else {
        ang = vec3_horz_angle(&m_pos, &node);
        if (angle_delta(ang, m_prev_angle.y) < DEG(45)) {
            ysave = m_pos.y;
            {
                int s = FX_Div(lim, len);
                vec3_mul_scalar(&scaled, &delta, s);
                VEC_Subtract(&m_pos, &scaled, &m_pos);
            }
            if (m_speed.y > 0) {
                m_pos.y = ysave;
            }
            if (m_action_step == FLEE_STEP_RUN) {
                if (m_with_mesh_clsn.is_on_wall() != 0) {
                    m_speed.y = FX32_CONST(10);
                    m_action_step = FLEE_STEP_JUMP_OFF_WALL;
                }
            }
        }
    }
    return 1;
}

int daMip_c::state_flee_init()
{
    extern AnimationFileRef g_mip_run_animation_file;

    FxVec3 v;
    FxVec3 nodes[2];
    int i;
    int d0;

    daPly_c* p = closest_player();
    m_action_step = FLEE_STEP_RUN;
    if (p) {
        const FxVec3& player_pos = p->m_pos;
        v = player_pos;
        PathRef pathptr;
        int indices[2];
        pathptr.from_id(mPathId);

        indices[0] = m_path_node_index - 1;
        if (m_path_node_index - 1 < 0)
            indices[0] = m_num_path_nodes - 1;
        indices[1] = m_path_node_index + 1;
        if (m_path_node_index + 1 >= m_num_path_nodes)
            indices[1] = 0;

        for (i = 0; i < MIP_NUM_PATH_NODES_TRACKED; i++)
            pathptr.get_node(nodes[i], indices[i]);

        m_path_dir = 1;
        d0 = vec3_dist(&v, &nodes[0]);
        if (d0 > vec3_dist(&v, &nodes[1]))
            m_path_dir = -1;
    }

    m_anm_model.set_anim((BCAFile*)g_mip_run_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daMip_c::state_startle_main()
{
    extern MipStatePair s_flee_state;

    if (m_anm_model.finished() != 0)
        set_state(&s_flee_state);
    return 1;
}

int daMip_c::state_startle_init()
{
    extern AnimationFileRef g_mip_run_st_animation_file;

    m_anm_model.set_anim((BCAFile*)g_mip_run_st_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    return 1;
}

int daMip_c::state_idle_main()
{
    extern MipStatePair s_startle_state;
    extern AnimationFileRef g_mip_run_animation_file;
    extern AnimationFileRef g_mip_run_ed_animation_file;
    extern AnimationFileRef g_mip_wait_animation_file;
    extern AnimationFileRef g_mip_run_st_animation_file;

    daPly_c* player = closest_player();
    if (player == 0)
        return 1;

    if (test_water_below() == 1) {
        FxVec3 sp(m_pos.x, m_floor_y + FX32_CONST(3), m_pos.z);
        m_dust_particle = ParticleFx::EffectSystem::new_fit_water(
                m_dust_particle, PTCL_WATER_SURFACE_MOVE, sp.x, sp.y, sp.z, 0
        );
    }

    FxVec3 pp;
    const FxVec3& player_pos = player->m_pos;
    pp = player_pos;
    int lim = FX32_CONST(1000);
    if (m_rabbit_id == MIP_KEY_RABBIT_ID)
        lim = FX32_CONST(750);

    if (vec3_horz_dist(&m_pos, &pp) < lim) {
        int t = m_rabbit_id;
        int cond = 0;
        if (t == MIP_KEY_RABBIT_ID || t == 1 || (t == 4 && m_character_id == PLAYER_CHAR_LUIGI)
            || (t == 4 && m_character_id == PLAYER_CHAR_YOSHI)) {
            if (m_pos.y + FX32_CONST(100) <= pp.y)
                cond = 1;
        }
        if (!cond) {
            m_horz_speed = 0;
            set_state(&s_startle_state);
            return 1;
        }
    }

    u32 r = (u32)random_int_internal(&g_actor_rng.value) >> 8;
    if (m_rabbit_id == 1) {
        if (vec3_horz_dist(&m_pos, &pp) < FX32_CONST(1200)) {
            m_target_ang_y = vec3_horz_angle(&m_pos, &pp) + DEG(180);
            m_state_timer = MIP_STATE_IDLE_MAIN_STATE_TIMER_FRAMES;
        }
    }

    if (m_anm_model.finished() != 0) {
        switch (m_action_step) {
            case IDLE_STEP_RUN_START:
                m_horz_speed = FX32_CONST(4);
                m_anm_model.set_anim(
                        (BCAFile*)g_mip_run_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
                (m_action_step)++;
                break;
            case IDLE_STEP_RUN:
                m_anm_model.set_anim(
                        (BCAFile*)g_mip_run_ed_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
                );
                m_horz_speed = 0;
                (m_action_step)++;
                break;
            case IDLE_STEP_RUN_END:
                m_state_timer = (s16)((r & MIP_IDLE_RAND_MASK) + MIP_STATE_IDLE_MAIN_STATE_TIMER_FRAMES);
                m_anm_model.set_anim((BCAFile*)g_mip_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
                m_action_step = IDLE_STEP_WAIT;
                break;
        }
    }

    if (m_action_step == IDLE_STEP_WAIT && m_state_timer == 0) {
        m_target_ang_y = vec3_horz_angle(&m_pos, &m_idle_pos);
        m_target_ang_y += MIP_IDLE_HEADING_BIAS - ((r & MIP_IDLE_HEADING_RAND_MASK) << 12);
        m_anm_model.set_anim((BCAFile*)g_mip_run_st_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        m_action_step = IDLE_STEP_RUN_START;
    }

    approach_angle(&m_prev_angle.y, m_target_ang_y, 1, DEG(7.03125), DEG(7.03125));
    return 1;
}

int daMip_c::state_idle_init()
{
    extern AnimationFileRef g_mip_wait_animation_file;

    m_anm_model.set_anim((BCAFile*)g_mip_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_idle_pos = m_pos;
    m_action_step = IDLE_STEP_WAIT;
    m_state_timer = 0;
    return 1;
}

int daMip_c::set_state(void* record)
{
    MipStatePair* state;

    m_state = (s32)record;
    state = (MipStatePair*)m_state;
    if (state->a == 0)
        return 1;
    return (this->*(state->a))();
}

void daMip_c::update_matrix_and_shadow()
{
    Mat4x3 result;
    FxVec3 t;
    vec3_asr(&t, &m_pos, MIP_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, t.x, t.y, t.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3 = g_scratch_mtx;
    MTX_Concat43(m_anm_model.data.transforms, &m_anm_model.mat4x3, &result);
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x >> 3, (m_pos.y - FX32_CONST(14)) >> 3, m_pos.z >> 3);
    m_shadow_mtx = g_scratch_mtx;
    drop_shadow_rad_height(m_shadow_model1, m_shadow_mtx, FX32_CONST(70), FX32_CONST(600), MIP_SHADOW_ALPHA);
}

void daMip_c::update_carried_matrix()
{
    int idx;
    Mat4x3* res;
    if (!m_talking_player)
        return;
    if (!m_talking_player->m_carry_matrix)
        return;
    idx = 0;
    if (m_talking_player->is_front_sliding() || m_talking_player->lost_grabbed_object()) {
        idx = 1;
    }
    if (m_talking_player->create_param == PLAYER_CHAR_WARIO) {
        idx = (idx + MIP_CARRY_WARIO_ROWS) & MIP_CARRY_INDEX_MASK;
    }
    res = update_carry(*m_talking_player, s_mip_carry_offsets[idx]);
    m_anm_model.mat4x3 = *res;
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x >> 3, (m_pos.y - FX32_CONST(12)) >> 3, m_pos.z >> 3);
    m_shadow_mtx = g_scratch_mtx;
    drop_shadow_rad_height(m_shadow_model1, m_shadow_mtx, FX32_CONST(70), FX32_CONST(600), MIP_SHADOW_ALPHA);
}

void daMip_c::update_mirror_shadow()
{
    FxVec3 v;
    FxVec3 res;
    FxVec3 vd;

    v.x = 0;
    v.y = 0;
    v.z = 0;
    res.x = 0;
    res.y = 0;
    res.z = 0;
    vd.x = 0;
    vd.y = 0;
    vd.z = 0;

    vd = m_pos;
    vd.x = FX32_CONST(4230);
    v.z = vec3_horz_dist(&m_pos, &vd);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, vec3_horz_angle(&m_pos, &vd));
    MTX_MultVec43(&v, &g_scratch_mtx, &res);
    {
        int t;
        vd.x = vd.x + res.x;
        t = m_pos.y;
        vd.y = t;
        vd.z = vd.z + res.z;
        matrix4_x3_from_translation(&g_scratch_mtx, vd.x >> 3, (t - FX32_CONST(12)) >> 3, vd.z >> 3);
    }
    m_mirror_mtx = g_scratch_mtx;
    drop_shadow_rad_height(m_shadow_model2, m_mirror_mtx, FX32_CONST(70), FX32_CONST(600), MIP_SHADOW_ALPHA);
}

int daMip_c::cleanup_resources()
{
    extern ModelFileRef g_mip_key_model_file;
    extern AnimationFileRef g_mip_hold_animation_file;
    extern AnimationFileRef g_mip_run_animation_file;
    extern AnimationFileRef g_mip_run_ed_animation_file;
    extern AnimationFileRef g_mip_run_st_animation_file;
    extern AnimationFileRef g_mip_wait_animation_file;
    extern ModelFileRef g_mip_model_file;

    g_mip_key_model_file.release();
    g_mip_hold_animation_file.release();
    g_mip_run_animation_file.release();
    g_mip_run_ed_animation_file.release();
    g_mip_run_st_animation_file.release();
    g_mip_wait_animation_file.release();
    g_mip_model_file.release();
    return 1;
}

void daMip_c::on_pending_destroy()
{ }

int daMip_c::render()
{
    extern signed char g_current_sublevel;
    extern signed char g_current_area_id;

    if (m_is_disabled == 1)
        return 1;

    if (is_in_yoshi_mouth(this))
        return 1;

    m_scale.x = FX32_CONST(1.3125);
    m_scale.z = m_scale.x;
    m_scale.y = m_scale.z;

    {
        ModelParts* components = &m_anm_model.data;
        BMDFile* model_data = components->model_file;
        BMDMaterial* mat = (BMDMaterial*)components->materials;
        for (unsigned int i = 0; i < model_data->num_materials; i++) {
            mat->tex_image_param = m_material_color;
            mat++;
        }
    }

    if (g_current_sublevel == SUBLEVEL_CASTLE_2F && g_current_area_id == MIP_MIRROR_AREA_ID) {
        render_mirror_image();
    }

    m_anm_model.render(&m_scale);
    return 1;
}

void daMip_c::render_mirror_image()
{
    Mat4x3 saved;
    saved = m_anm_model.mat4x3;
    m_anm_model.mat4x3.t.x = FX32_CONST(1057.5) - m_anm_model.mat4x3.t.x;
    MTX_Scale43_Veneer(&g_scratch_mtx, -FX32_CONST(1.0), FX32_CONST(1.0), FX32_CONST(1.0));
    MTX_Concat33(&m_anm_model.mat4x3, &g_scratch_mtx, &m_anm_model.mat4x3);
    m_anm_model.clear_material_flags(MIP_MIRROR_FLAG_BACK);
    m_anm_model.set_material_flags(MIP_MIRROR_FLAG_FRONT);
    m_anm_model.dExtAnmModel_c::render(&m_scale);
    m_anm_model.apply_opacity(MIP_OPACITY_FULL, 0);
    m_anm_model.set_material_flags(MIP_MIRROR_FLAG_BACK);
    m_anm_model.clear_material_flags(MIP_MIRROR_FLAG_FRONT);
    m_anm_model.mat4x3 = saved;
}

int daMip_c::behavior()
{
    extern s8 g_current_sublevel;
    extern s8 g_current_area_id;
    extern dActor_c* g_castle_key_rabbit;
    extern AnimationFileRef g_mip_wait_animation_file;
    extern MipStatePair s_save_talk_state;
    extern MipStatePair s_caught_state;
    extern MipStatePair s_released_state;
    extern MipStatePair s_mip_talk_state;

    daPly_c* player;

    if (g_current_sublevel != SUBLEVEL_PLAYROOM) {
        if (m_is_disabled == 1) {
            if (g_save_block.file.event_flags & FILE_EVENT_LAKITU_TALK_DONE)
                m_is_disabled = 0;
            return 1;
        }
    } else {
        player = closest_player();
        if (player == 0)
            return 1;
        if (!(g_save_block.file.event_flags & FILE_EVENT_LAKITU_TALK_DONE)
            || m_character_id != player->m_character) {
            m_is_disabled = 1;
            return 1;
        }
        m_is_disabled = 0;
    }

    if (m_rabbit_id == MIP_KEY_RABBIT_ID && !(g_save_block.file.file_flags & FILE_FLAG_RABBIT_7_KEY_TAKEN))
        g_castle_key_rabbit = this;

    if (m_is_glowing != 0) {
        FxVec3 pv = m_pos;
        pv.y += FX32_CONST(60);
        m_glow_particle = ParticleFx::EffectSystem::New(m_glow_particle, MIP_GLOW_PARTICLE, pv.x, pv.y, pv.z, 0, 0);
    }

    {
        u32 talk_step = m_talk_state;
        if (talk_step < MIP_TALK_STATE_DROPPED) {
            if (is_in_yoshi_mouth(this) == 1) {
                daPly_c* talker = m_talking_player;
                if (talker != 0) {
                    if (talk_step == 0) {
                        FxVec3 pos = m_pos;
                        int soundId;
                        int messageId;
                        int t;
                        DialogMessage::prepare_talk();
                        t = m_rabbit_id;
                        if (t != MIP_KEY_RABBIT_ID) {
                            if (is_rabbit_caught(t, talker->create_param) == 0) {
                                Audio::play_sub(
                                        NCS_BGM_USAGI_1,
                                        MIP_VOLUME_DUCKED_JINGLE,
                                        SOUND_VOLUME_MAX,
                                        MIP_MUSIC_FADE_DUCK,
                                        0
                                );
                                if (m_rabbit_id != MIP_RABBIT_ID_ALT_VOICE) {
                                    soundId = NCS_SE_SCT_USAGI_1_EATEN;
                                    messageId = MIP_MSG_EATEN_NEW;
                                } else {
                                    soundId = NCS_SE_SCT_USAGI_0_EATEN;
                                    messageId = MIP_MSG_EATEN_NEW_ALT_VOICE;
                                }
                            } else if (m_is_glowing == 0) {
                                Audio::play_sub(
                                        NCS_BGM_USAGI_0,
                                        MIP_VOLUME_DUCKED_JINGLE,
                                        SOUND_VOLUME_MAX,
                                        MIP_MUSIC_FADE_DUCK,
                                        0
                                );
                                if (m_rabbit_id != MIP_RABBIT_ID_ALT_VOICE) {
                                    soundId = NCS_SE_SCT_USAGI_1_EATEN;
                                    messageId = MIP_MSG_EATEN_AGAIN;
                                } else {
                                    soundId = NCS_SE_SCT_USAGI_0_EATEN;
                                    messageId = MIP_MSG_EATEN_AGAIN_ALT_VOICE;
                                }
                            } else {
                                Audio::play_sub(
                                        NCS_BGM_USAGI_1,
                                        MIP_VOLUME_DUCKED_JINGLE,
                                        SOUND_VOLUME_MAX,
                                        MIP_MUSIC_FADE_DUCK,
                                        0
                                );
                                if (SaveImage::num_glowing_rabbits_found() == MIP_MAX_GLOWING_RABBITS - 1) {
                                    messageId = MIP_MSG_EATEN_GLOWING_LAST;
                                    soundId = NCS_SE_SCT_USAGI_0_EATEN;
                                } else {
                                    soundId = NCS_SE_SCT_USAGI_1_EATEN;
                                    messageId = MIP_MSG_EATEN_GLOWING;
                                }
                            }
                        } else {
                            Audio::play_sub(
                                    NCS_BGM_USAGI_1,
                                    MIP_VOLUME_DUCKED_JINGLE,
                                    SOUND_VOLUME_MAX,
                                    MIP_MUSIC_FADE_DUCK,
                                    0
                            );
                            messageId = MIP_MSG_EATEN_KEY_RABBIT;
                            soundId = NCS_SE_SCT_USAGI_0_EATEN;
                        }
                        pos.y += FX32_CONST(100);
                        if (talker->show_message(*this, messageId, 0, 0, 0) == 1) {
                            play_bank3_sound_at_position(soundId, &m_cam_space_pos);
                            m_talk_state = 1;
                        }
                    } else if (talk_step == 1 && talker->get_talk_state() == PLAYER_TALK_NONE) {
                        talker->drop_actor();
                        m_talk_state = MIP_TALK_STATE_DROPPED;
                        talker->m_state_flags |= PLAYER_SF_HELD_BY_MESSAGE;
                    }
                }
            }
        }
    }

    if (update_yoshi_eat(m_with_mesh_clsn) != 0) {
        md_cc_ac_c.clear();
        if (m_eaten_by_yoshi != 0) {
            if (m_spit_out_timer == MIP_BEHAVIOR_SPIT_OUT_TIMER_FRAMES_LIMIT)
                m_horz_speed = 0;
            if (m_spit_out_timer == 0)
                md_cc_ac_c.refresh_frame();
        }
        if (m_eaten_by_yoshi == 1) {
            m_eaten_timer++;
            if (m_eaten_timer > MIP_BEHAVIOR_EATEN_TIMER_FRAMES_LIMIT) {
                m_eaten_by_yoshi = 0;
                m_eaten_timer = 0;
            }
        }
        update_matrix_and_shadow();
        m_catch_state = MIP_CATCH_STATE_CAUGHT;
        set_state(&s_caught_state);
        m_anm_model.set_anim((BCAFile*)g_mip_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        if (m_talking_player == 0)
            m_talking_player = closest_player();
        return 1;
    }

    if (m_catch_state != 0) {
        void* p = (void*)m_state;
        if (p != &s_caught_state && p != &s_save_talk_state && p != &s_released_state
            && p != &s_mip_talk_state) {
            set_state(&s_caught_state);
            m_anm_model.set_anim((BCAFile*)g_mip_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        }
        m_horz_speed = 0;
    }

    dec_if_above0_short(&m_state_timer);

    {
        MipStatePair* state = (MipStatePair*)m_state;
        if (state->b != 0)
            (this->*(state->b))();
    }

    m_anm_model.advance();

    if (is_flag_set(this, ACTOR_FLAG_CARRIED))
        update_carried_matrix();
    else
        update_matrix_and_shadow();

    if (g_current_sublevel == SUBLEVEL_CASTLE_2F && g_current_area_id == MIP_MIRROR_AREA_ID)
        update_mirror_shadow();

    if (!is_flag_set(this, ACTOR_FLAG_CARRIED)) {
        if ((void*)m_state != &s_caught_state || m_catch_state != 0)
            update_pos(&md_cc_ac_c);
        m_angle.x = m_prev_angle.x;
        m_angle.y = m_prev_angle.y;
        m_angle.z = m_prev_angle.z;
        update_wm_clsn(m_with_mesh_clsn, 0);
        if ((void*)m_state != &s_caught_state)
            update_grab();
    }

    if ((void*)m_state != &s_caught_state) {
        md_cc_ac_c.clear();
        md_cc_ac_c.refresh_frame();
    }

    return 1;
}

int daMip_c::init_resources()
{
    extern AnimationFileRef g_mip_hold_animation_file;
    extern AnimationFileRef g_mip_run_animation_file;
    extern AnimationFileRef g_mip_run_ed_animation_file;
    extern AnimationFileRef g_mip_run_st_animation_file;
    extern AnimationFileRef g_mip_wait_animation_file;
    extern ModelFileRef g_mip_key_model_file;
    extern ModelFileRef g_mip_model_file;
    extern MipStatePair s_mip_idle_state;
    extern s32 s_glowing_rabbits_found;
    extern s8 g_current_sublevel;

    void* player;
    void* closest;
    int rabbit_id;

    dExtFrameCtrl_c::load_file(g_mip_hold_animation_file);
    dExtFrameCtrl_c::load_file(g_mip_run_animation_file);
    dExtFrameCtrl_c::load_file(g_mip_run_ed_animation_file);
    dExtFrameCtrl_c::load_file(g_mip_run_st_animation_file);
    dExtFrameCtrl_c::load_file(g_mip_wait_animation_file);
    dExtSimpleModel_c::load_file(g_mip_key_model_file);
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_mip_model_file), 1, -1);
    m_shadow_model1.init_cylinder();
    m_shadow_model2.init_cylinder();

    mPathId = create_param & MIP_PATH_ID_PARAM_MASK;
    if (mPathId == MIP_ID_UNSET)
        mPathId = 0;

    m_rabbit_id = ((s32)create_param & MIP_PARAM_RABBIT_ID_MASK) >> MIP_PARAM_RABBIT_ID_SHIFT;
    if (m_rabbit_id == MIP_ID_UNSET)
        m_rabbit_id = 0;

    m_character_id = ((s32)create_param & MIP_PARAM_CHARACTER_MASK) >> MIP_PARAM_CHARACTER_SHIFT;
    if (m_character_id == MIP_NO_CHARACTER)
        m_character_id = PLAYER_CHAR_MARIO;

    rabbit_id = m_rabbit_id;
    if (rabbit_id != MIP_KEY_RABBIT_ID) {
        if (!(g_save_block.file.file_flags & FILE_FLAG_PLAYROOM_TOAD_TALK_DONE))
            return 0;
    }

    if ((rabbit_id == 5 && m_character_id == PLAYER_CHAR_MARIO)
        || (rabbit_id == 1 && m_character_id == PLAYER_CHAR_LUIGI)
        || (rabbit_id == MIP_RABBIT_ID_ALT_VOICE && m_character_id == PLAYER_CHAR_YOSHI)) {
        if (!(g_save_block.file.event_flags & FILE_EVENT_BASEMENT_WATER_DRAINED))
            return 0;
    }

    m_vert_accel = -FX32_CONST(1.0);
    m_terminal_velocity = -FX32_CONST(30);
    md_cc_ac_c.init(
            this,
            FX32_CONST(80),
            FX32_CONST(100),
            DCC_CHAR_PROJECTILE | DCC_COLLECTABLE | DCC_ENEMY | DCC_PLAYER_INTERACT,
            DCC_GRAB | DCC_YOSHI_TONGUE
    );
    m_talking_player = 0;
    m_anm_model.speed = FX32_ONE;
    m_with_mesh_clsn.init(this, FX32_CONST(40), FX32_CONST(40), 0, 0);
    {
        PathRef path;
        path.from_id(mPathId);
        m_path_node_index = 1;
        path.get_node(m_pos, m_path_node_index);
        m_num_path_nodes = path.count_points();
    }
    update_matrix_and_shadow();
    m_eating_player = 0;
    m_scale.x = FX32_ONE;
    m_scale.z = m_scale.x;
    m_scale.y = m_scale.z;

    if (m_rabbit_id == MIP_KEY_RABBIT_ID) {
        if (g_save_block.file.file_flags & FILE_FLAG_RABBIT_7_KEY_TAKEN)
            return 0;
        m_is_disabled = 1;
    } else {
        player = closest_player();
        if (player == 0)
            return 0;
        if (g_current_sublevel != SUBLEVEL_PLAYROOM) {
            if (m_character_id != ((daPly_c*)player)->m_character)
                return 0;
        }
    }

    m_color_variant = m_character_id + 1;
    if (m_character_id == PLAYER_CHAR_YOSHI)
        m_color_variant = 0;

    if (m_rabbit_id == MIP_KEY_RABBIT_ID) {
        m_color_variant = 0;
    } else {
        closest = closest_player();
        if (closest != 0) {
            int v;
            v = ((daPly_c*)closest)->create_param;
            if (g_current_sublevel == SUBLEVEL_PLAYROOM)
                v = 1;
            if (is_rabbit_caught(m_rabbit_id, v) != 0 && s_glowing_rabbits_found < MIP_MAX_GLOWING_RABBITS) {
                u32 rnd = (u32)random_int_internal(&g_actor_rng.value) >> 8;
                if (count_stars() >= MIP_STARS_GLOW_TIER_HIGH) {
                    if (((daPly_c*)closest)->create_param == PLAYER_CHAR_YOSHI) {
                        if ((rnd & MIP_GLOW_ODDS_HIGH_YOSHI) == 0)
                            m_color_variant = MIP_COLOR_VARIANT_GLOWING;
                    } else {
                        if ((rnd & MIP_GLOW_ODDS_HIGH) == 0)
                            m_color_variant = MIP_COLOR_VARIANT_GLOWING;
                    }
                } else if (count_stars() >= MIP_STARS_GLOW_TIER_LOW) {
                    if (((daPly_c*)closest)->create_param == PLAYER_CHAR_YOSHI) {
                        if ((rnd & MIP_GLOW_ODDS_LOW_YOSHI) == 0)
                            m_color_variant = MIP_COLOR_VARIANT_GLOWING;
                    } else {
                        if ((rnd & MIP_GLOW_ODDS_LOW) == 0)
                            m_color_variant = MIP_COLOR_VARIANT_GLOWING;
                    }
                }
                if (m_color_variant == MIP_COLOR_VARIANT_GLOWING) {
                    s_glowing_rabbits_found += 1;
                    m_is_glowing = 1;
                }
            }
        }
    }

    if (g_current_sublevel == SUBLEVEL_CASTLE_2F) {
        if (m_area_id == MIP_MIRROR_AREA_ID)
            m_flags = ACTOR_FLAG_CARRY_HIGH | ACTOR_FLAG_NOT_THROWABLE | ACTOR_FLAG_GRABBABLE;
    }
    m_material_color = (m_color_variant << 1) + m_anm_model.data.materials->tex_image_param;
    set_state(&s_mip_idle_state);
    return 1;
}

s32 daMip_c::on_yoshi_try_eat()
{
    unsigned char v = m_eaten_by_yoshi;
    if (v != 0)
        return YOSHI_EAT_NONE;
    return YOSHI_EAT_CARRY;
}

daMip_c* da_mip_c_class_init(void)
{
    return new daMip_c();
}

extern "C" SpawnInfo<daMip_c> g_profile_mip
        = { da_mip_c_class_init, 0x00bb, 0x0053, 0x00008282, 0x00064000, 0x000c8000, 0x01000000, 0x01000000 };

ModelFileRef g_mip_key_model_file(ASSET_MIP_KEY_BMD);
ModelFileRef g_mip_model_file(ASSET_MIP_BMD);
AnimationFileRef g_mip_hold_animation_file(ASSET_MIP_HOLD_BCA);
AnimationFileRef g_mip_run_animation_file(ASSET_MIP_RUN_BCA);
AnimationFileRef g_mip_run_ed_animation_file(ASSET_MIP_RUN_ED_BCA);
AnimationFileRef g_mip_run_st_animation_file(ASSET_MIP_RUN_ST_BCA);
AnimationFileRef g_mip_wait_animation_file(ASSET_MIP_WAIT_BCA);
FxVec3 s_mip_carry_offsets[4] = {
    FxVec3(0x1c000, -0x2a000, 0x18000),
    FxVec3(0x1c000, -0x14000, 0x32000),
    FxVec3(0x2b000, -0x2a000, 0x18000),
    FxVec3(0x30000, -0xa000, 0x32000),
};
MipStatePair s_mip_idle_state = { s_state_idle_init_pmf, s_state_idle_main_pmf };
MipStatePair s_startle_state = { s_state_startle_init_pmf, s_state_startle_main_pmf };
MipStatePair s_flee_state = { s_state_flee_init_pmf, s_state_flee_main_pmf };
MipStatePair s_rest_state = { s_state_rest_init_pmf, s_state_rest_main_pmf };
MipStatePair s_caught_state = { s_state_caught_init_pmf, s_state_caught_main_pmf };
MipStatePair s_released_state = { s_state_released_init_pmf, s_state_released_main_pmf };
MipStatePair s_mip_talk_state = { s_mip_state_talk_init_pmf, s_mip_state_talk_main_pmf };
MipStatePair s_save_talk_state = { s_state_save_talk_init_pmf, s_state_save_talk_main_pmf };
int s_glowing_rabbits_found = SaveImage::num_glowing_rabbits_found();
