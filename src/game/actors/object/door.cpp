enum DaDoorCAssetId {
    ASSET_OBJ_DOOR0_STAR_BMD = 0x043e,
    ASSET_OBJ_DOOR0_STAR1_BMD = 0x043f,
    ASSET_OBJ_DOOR0_STAR10_BMD = 0x0440,
    ASSET_OBJ_DOOR0_STAR3_BMD = 0x0441,
    ASSET_OBJ_DOOR1_BMD = 0x0443,
    ASSET_OBJ_DOOR2_BORO_BMD = 0x0444,
    ASSET_OBJ_DOOR4_YAMI_BMD = 0x0445,
    ASSET_OBJ_DOOR5_HORROR_BMD = 0x0446,
    ASSET_DOOR_OPEN_BCA = 0x9c08,
    ASSET_OBJ_DOOR0_BMD = 0x9c09,
    ASSET_OBJ_DOOR0_KEYHOLE_BMD = 0x9c0a,
    ASSET_OBJ_DOOR3_TETSU_BMD = 0x9c0b
};

#pragma defer_codegen off

#include "game/actors/object/door.h"
#include "game/player/player_actor.h"
#include "engine/save/save_file.h"
#include "base_types.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "game/camera/camera.h"
#include "game/actors/item/key.h"
#include "engine/model/model_simple.h"
#include "engine/animation/frame_control.h"
#include "game/actor/game_actor.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

struct DoorVariantInfo {
    ModelFileRef* file;
    ModelFileRef* key_file;
    s8 stars_needed;
    s8 key_index;
    s8 flag_shift;

    s8 pad_b;
    s16 msg;
    s16 pad_e;
};

enum DoorVariant {
    DOOR_FIRST_KEY_MODEL = 9,

    DOOR_LAST_KEY_MODEL = 0xd,

    DOOR_ALT_SOUND = 0x10
};

enum DoorSound {
    SND_SWING_START = 4,
    SND_SWING_END = 5,
    SND_SWING_START_ALT = 6,
    SND_SWING_END_ALT = 7
};

enum DoorSaveFlag {
    DOOR_SAVE_HAVE_KEY = 2,

    DOOR_SAVE_KEY_UNLOCKED = 0x100,

    DOOR_SAVE_STAR_UNLOCKED = 0x8000
};

#define DOOR_CAMERA_FLAGS 0xc00

enum {
    ACTOR_OBJ_KEY = 0x11a
};

#define DOOR_POS_SHIFT 3
#define DOOR_CHAR_ROOM_FRAMES 64
#define DOOR_VOLUME_RESTORE_FRAME 10
#define DOOR_DEBUT_FRAMES 120
#define DOOR_INTRO_BEFORE_END 0x28
#define DOOR_KEY_VOICE_BEFORE_END 0x1c
#define DOOR_END_BEFORE_END 0x18
#define DOOR_KEY_COLLECT_ANIM 2
#define DOOR_KUPPA_MSG 0x87
#define DOOR_MSG_ARG 2
#define DOOR_RABBIT_KEY_INDEX 6
#define DOOR_STAR_KEY_INDEX 5
#define DOOR_MSG_RABBITS_FOUND 0x28
#define DOOR_MSG_RABBITS_MISSING 0x23
#define DOOR_MSG_NEED_KEY 0x17
#define DOOR_ANY_KEY_BITS 0xbe
#define DOOR_LAST_PLAIN_KEY_MODEL 0xb
#define DOOR_KEY_MODEL_BIAS 7
#define DOOR_KEY_IDX_BIAS 8
#define DOOR_KEY_MODEL_SKIPPED 0xc

typedef int (daDoor_c::*da_door_state_pmf)(int);
struct DaDoorStateRecord {
    da_door_state_pmf enter;
    da_door_state_pmf execute;
};

struct Vector316;

extern "C" unsigned int sound_play_bank3_2_d(unsigned int a);
void play_bank3_sound_at_position(unsigned int a, const FxVec3* b);
unsigned char count_stars(void);
extern "C" void change_area(int areaID);
void show_area(int idx);
unsigned char is_area_showing(int idx);
void set_touch_screen_delay(void);
void load_key_models(int idx);
void unload_key_models(int idx);
extern "C" {
int try_start_character_intro(void* p);
int angle_delta(int a, int b);
}

extern DoorVariantInfo g_door_variant_table[19];

extern unsigned char g_door_character_intro_active;

extern unsigned short s_kuppa_msg_bgm_countdown[];

extern da_door_state_pmf __ptmf_null;

unsigned char s_key_model_characters[4] = { 0x00, 0x01, 0x02, 0x00 };

extern dCamera_c* g_camera;
extern unsigned char g_local_player_id;
extern daPly_c* g_players[];
extern unsigned char g_game_mode;
extern signed char g_next_sublevel;
extern int g_music_volume;
extern int g_sub_volume;
extern FxVec3 g_zero_vector3;
extern ModelFileRef g_power_star_model_file;
extern ModelFileRef g_koopa_key_model_file;

extern ModelFileRef* g_key_model_files[];

ModelFileRef g_regular_door_model_file(ASSET_OBJ_DOOR0_BMD);
ModelFileRef g_door_key_hole_model_file(ASSET_OBJ_DOOR0_KEYHOLE_BMD);
ModelFileRef g_obj_door0_star_model_file(ASSET_OBJ_DOOR0_STAR_BMD);
ModelFileRef g_obj_door0_star1_model_file(ASSET_OBJ_DOOR0_STAR1_BMD);
ModelFileRef g_obj_door0_star3_model_file(ASSET_OBJ_DOOR0_STAR3_BMD);
ModelFileRef g_obj_door0_star10_model_file(ASSET_OBJ_DOOR0_STAR10_BMD);
ModelFileRef g_obj_door1_model_file(ASSET_OBJ_DOOR1_BMD);
ModelFileRef g_obj_door2_boro_model_file(ASSET_OBJ_DOOR2_BORO_BMD);
ModelFileRef g_rusted_metal_door_model_file(ASSET_OBJ_DOOR3_TETSU_BMD);
ModelFileRef g_obj_door4_yami_model_file(ASSET_OBJ_DOOR4_YAMI_BMD);
ModelFileRef g_obj_door5_horror_model_file(ASSET_OBJ_DOOR5_HORROR_BMD);
AnimationFileRef g_door_open_animation_file(ASSET_DOOR_OPEN_BCA);

DoorVariantInfo g_door_variant_table[19] = {
    { &g_regular_door_model_file, 0, -1, -1, -1, 0, -1, 0 },
    { &g_regular_door_model_file, &g_obj_door0_star_model_file, -1, -1, -1, 0, -1, 0 },
    { &g_regular_door_model_file, &g_obj_door0_star1_model_file, 1, -1, 0, 0, 25, 0 },
    { &g_regular_door_model_file, &g_obj_door0_star1_model_file, 1, -1, 1, 0, 25, 0 },
    { &g_regular_door_model_file, &g_obj_door0_star3_model_file, 3, -1, 2, 0, 26, 0 },
    { &g_regular_door_model_file, &g_obj_door0_star3_model_file, 3, -1, 3, 0, 26, 0 },
    { &g_regular_door_model_file, &g_obj_door0_star10_model_file, 8, -1, 4, 0, 27, 0 },
    { &g_regular_door_model_file, &g_door_key_hole_model_file, -1, 0, 0, 0, 24, 0 },
    { &g_regular_door_model_file, &g_door_key_hole_model_file, -1, 1, 1, 0, 24, 0 },
    { &g_regular_door_model_file, &g_door_key_hole_model_file, -1, 2, 2, 0, 32, 0 },
    { &g_regular_door_model_file, &g_door_key_hole_model_file, -1, 3, 3, 0, 33, 0 },
    { &g_regular_door_model_file, &g_door_key_hole_model_file, -1, 4, 4, 0, 34, 0 },
    { &g_regular_door_model_file, &g_door_key_hole_model_file, -1, 5, 5, 0, 24, 0 },
    { &g_regular_door_model_file, &g_door_key_hole_model_file, -1, 6, 6, 0, 24, 0 },
    { &g_obj_door1_model_file, 0, -1, -1, -1, 0, -1, 0 },
    { &g_obj_door2_boro_model_file, 0, -1, -1, -1, 0, -1, 0 },
    { &g_rusted_metal_door_model_file, 0, -1, -1, -1, 0, -1, 0 },
    { &g_obj_door4_yami_model_file, 0, -1, -1, -1, 0, -1, 0 },
    { &g_obj_door5_horror_model_file, 0, -1, -1, -1, 0, -1, 0 },
};

DaDoorStateRecord s_stay_closed_state = { __ptmf_null, (da_door_state_pmf)&daDoor_c::st_stay_closed_main };
DaDoorStateRecord s_talking_to_player_state = { (da_door_state_pmf)&daDoor_c::st_talking_to_player_init,
                                                (da_door_state_pmf)&daDoor_c::st_talking_to_player_main };
DaDoorStateRecord s_unlocking_with_star_state = { (da_door_state_pmf)&daDoor_c::st_unlocking_with_star_init,
                                                  (da_door_state_pmf)&daDoor_c::st_unlocking_with_star_main };
DaDoorStateRecord s_unlocking_with_key_state = { (da_door_state_pmf)&daDoor_c::st_unlocking_with_key_init,
                                                 (da_door_state_pmf)&daDoor_c::st_unlocking_with_key_main };
DaDoorStateRecord s_open_close_state = { (da_door_state_pmf)&daDoor_c::st_open_close_init,
                                         (da_door_state_pmf)&daDoor_c::st_open_close_main };
DaDoorStateRecord s_char_change_state = { (da_door_state_pmf)&daDoor_c::st_char_change_init,
                                          (da_door_state_pmf)&daDoor_c::st_char_change_main };
DaDoorStateRecord s_open_close_near_end_state = { (da_door_state_pmf)&daDoor_c::st_open_close_init_near_end,
                                                  (da_door_state_pmf)&daDoor_c::st_open_close_main };
DaDoorStateRecord s_wait_state = { __ptmf_null, (da_door_state_pmf)&daDoor_c::st_wait_main };
DaDoorStateRecord s_char_intro_state = { __ptmf_null, (da_door_state_pmf)&daDoor_c::st_char_intro_main };

daDoor_c::~daDoor_c()
{ }

int daDoor_c::st_char_intro_main(int p)
{
    if (!update_char_intro((daPly_c*)p)) {
        g_door_character_intro_active = 0;
        if (create_param != DOOR_LAST_KEY_MODEL) {
            SaveImage::set_character_intro(m_key_model_idx - 1);
        } else {
            Audio::change_music_volume(SOUND_VOLUME_MAX, FX32_CONST(12.7));
        }
        set_state(&s_stay_closed_state, p);
    }
    return 1;
}

int daDoor_c::st_wait_main(int state_arg)
{
    if (daDoor_c::fade_out_kuppa_msg_bgm()) {
        set_state(&s_stay_closed_state, state_arg);
    }
    return 1;
}

int daDoor_c::st_char_change_main(daPly_c* pl)
{
    m_model.advance();
    if (m_model.finished() != 0) {
        if (m_timer == 0) {
            if (create_param != DOOR_LAST_KEY_MODEL) {
                unsigned int ch = s_key_model_characters[m_key_model_idx - 1];
                if (ch == g_save_block.file.m_character)
                    ch = SAVE_CHAR_YOSHI;
                pl->set_real_character(ch);
                if (g_door_character_intro_active != 0) {
                    pl->m_has_no_cap = 1;
                    sound_play_bank3_2_d(NCS_SE_SCT_ENTER_CHARROOM);
                    m_timer = DOOR_CHAR_ROOM_FRAMES;
                    Audio::change_music_volume(0, FX32_CONST(25.4));
                } else {
                    sound_play_bank3_2_d(NCS_SE_SCT_ENTER_CHARROOM_1);
                }
            } else {
                m_timer = DOOR_CHAR_ROOM_FRAMES;
                if (g_door_character_intro_active != 0)
                    sound_play_bank2_2_d(NCS_SE_SYS_EMPTY_ROOM);
                else
                    sound_play_bank2_2_d(NCS_SE_SYS_EMPTY_ROOM_1);
                Audio::change_music_volume(0, FX32_CONST(25.4));
            }
            play_bank3_sound_at_position(
                    create_param == DOOR_ALT_SOUND ? SND_SWING_END_ALT : SND_SWING_END, &m_cam_space_pos
            );
        }
        if (dec_if_above0_byte(&m_timer) == 0) {
            void* r1 = g_door_character_intro_active != 0 ? 0 : &s_open_close_state;
            if (try_open_door(r1, pl) != 0) {
                if (g_door_character_intro_active != 0)
                    pl->open_big_door();
            } else {
                m_timer += 1;
            }
        } else {
            if (g_door_character_intro_active == 0 && m_timer == DOOR_VOLUME_RESTORE_FRAME
                && create_param == DOOR_LAST_KEY_MODEL) {
                Audio::change_music_volume(SOUND_VOLUME_MAX, FX32_CONST(12.7));
            }
        }
    }
    return 1;
}

void daDoor_c::st_char_change_init(daPly_c* r1)
{
    r1->open_big_door();
    m_timer = 0;
    st_open_close_init(r1, 0);
}

int daDoor_c::st_open_close_main(daPly_c* player)
{
    m_model.advance();
    if (g_door_character_intro_active != 0) {
        int f = m_model.curr_frame;
        if ((unsigned)(f << 4) >> 16 > (u16)(m_model.get_frame_count() - DOOR_INTRO_BEFORE_END))
            update_char_intro(player);
    }

    if (m_model.finished() != 0) {
        int t;
        if (g_door_character_intro_active != 0)
            set_state(&s_char_intro_state, (int)player);
        else
            set_state(&s_stay_closed_state, (int)player);
        if (m_scale.z < 0)
            t = m_angle.x;
        else
            t = m_angle.z;
        t = (s8)t;
        player->m_area_id = t;
        change_area(t);
        {
            g_camera->m_flags &= ~DOOR_CAMERA_FLAGS;
        }
        play_bank3_sound_at_position(
                create_param == DOOR_ALT_SOUND ? SND_SWING_END_ALT : SND_SWING_END, &m_cam_space_pos
        );
    } else if (m_key_model_idx != 0) {
        if (m_model.will_hit_frame((u16)(m_model.get_frame_count() - DOOR_KEY_VOICE_BEFORE_END)) != 0) {
            g_camera->m_flags &= ~DOOR_CAMERA_FLAGS;
            if (create_param != DOOR_LAST_KEY_MODEL) {
                Audio::play_char_voice(g_save_block.file.m_character, NCS_SE_VO_AFTER_CHG, m_cam_space_pos);
            } else if (g_door_character_intro_active == 0) {
                player->play_mamma_mia_sound();
            }
        }
    } else {
        if (m_model.will_hit_frame((u16)(m_model.get_frame_count() - DOOR_END_BEFORE_END)) != 0) {
            if (g_next_sublevel >= 0)
                m_model.speed = 0;
            g_camera->go_behind_player(g_local_player_id);
        }
    }
    return 1;
}

int daDoor_c::st_open_close_init_near_end()
{
    int n = m_model.get_frame_count();
    int f = ((unsigned short)(n - DOOR_END_BEFORE_END)) << 12;
    m_model.curr_frame = f;
    m_timer = 0;
    return 1;
}

int daDoor_c::st_open_close_init(daPly_c* pl, int unused)
{
    m_model.curr_frame = 0;
    show_area((signed char)m_angle.x);
    show_area((signed char)m_angle.z);
    g_camera->m_flags |= DOOR_CAMERA_FLAGS;
    play_bank3_sound_at_position(
            (create_param == DOOR_ALT_SOUND) ? SND_SWING_START_ALT : SND_SWING_START, &m_cam_space_pos
    );
    m_timer = 0;
    return 1;
}

int daDoor_c::st_unlocking_with_key_main(daPly_c* a2)
{
    if (!a2->is_unlocking_key_door()) {
        signed char sh = (((signed char*)g_door_variant_table) + (create_param << 4))[0xa];
        g_save_block.file.file_flags |= DOOR_SAVE_KEY_UNLOCKED << sh;
        set_state(&s_stay_closed_state, (int)a2);
    }
    return 1;
}

int daDoor_c::st_unlocking_with_key_init(daPly_c* p)
{
    FxVec3 pos;
    DoorVariantInfo* e;

    p->open_big_door();

    static FxVec3 s_front_off(FX32_CONST(75), 0, FX32_CONST(110));
    static FxVec3 s_back_off(FX32_CONST(75), 0, -FX32_CONST(110));

    place_player(p, &s_front_off, &s_back_off);

    static FxVec3 s_key_off(-FX32_CONST(76), 0, FX32_CONST(109));

    e = &g_door_variant_table[create_param];

    vec3_rotate_y_and_translate(&pos, &p->m_pos, p->m_angle.y, &s_key_off);

    {
        void* actor = dActor_c::spawn(ACTOR_OBJ_KEY, e->key_index, pos, &p->m_angle, p->m_area_id, -1);
        if (actor != 0) {
            ((daObjKey_c*)actor)->set_collect_anim(DOOR_KEY_COLLECT_ANIM);
        }
    }

    if (m_key_model_idx != 0) {
        g_door_character_intro_active = 1;
    }

    return 1;
}

int daDoor_c::st_unlocking_with_star_main(daPly_c* a2)
{
    if (!a2->is_opening_door_with_star()) {
        signed char sh = (((signed char*)g_door_variant_table) + (create_param << 4))[0xa];
        g_save_block.file.file_flags |= DOOR_SAVE_STAR_UNLOCKED << sh;
        try_open_door(&s_open_close_state, a2);
    }
    return 1;
}

int daDoor_c::st_unlocking_with_star_init()
{
    return 1;
}

int daDoor_c::st_talking_to_player_main(daPly_c* r1)
{
    daDoor_c::update_kuppa_msg_bgm();
    if (r1->get_talk_state() == PLAYER_TALK_NONE) {
        if (is_in_front_of_player(r1) == 0) {
            set_state(&s_wait_state, (int)r1);
        }
    }
    return 1;
}

int daDoor_c::st_talking_to_player_init()
{
    play_bank3_sound_at_position(NCS_SE_SCT_KPP_MESSAGE_MUTE, &m_cam_space_pos);
    daDoor_c::start_kuppa_msg_bgm(DOOR_KUPPA_MSG);
    return 1;
}

int daDoor_c::st_stay_closed_main(daPly_c* b)
{
    DoorVariantInfo* entry;

    if (is_in_front_of_player(b)) {
        entry = &g_door_variant_table[create_param];
        if (entry->stars_needed >= 0) {
            if ((g_save_block.file.file_flags & (DOOR_SAVE_STAR_UNLOCKED << entry->flag_shift)) == 0) {
                if (count_stars() < entry->stars_needed) {
                    if (daDoor_c::is_kuppa_msg_bgm_over() == 0)
                        return 1;
                    if (b->show_message(*this, entry->msg, &m_speed, 0, DOOR_MSG_ARG) != 0) {
                        set_state(&s_talking_to_player_state, (int)b);
                        return 1;
                    }
                } else if (b->try_talk_to_door(0) != 0) {
                    set_state(&s_unlocking_with_star_state, (int)b);
                    return 1;
                }
            }
        } else {
            int e9 = entry->key_index;
            if (e9 >= 0) {
                int val = g_save_block.file.file_flags;
                if ((val & (DOOR_SAVE_KEY_UNLOCKED << entry->flag_shift)) == 0) {
                    if ((val & (DOOR_SAVE_HAVE_KEY << e9)) == 0) {
                        if (daDoor_c::is_kuppa_msg_bgm_over() == 0)
                            return 1;
                        {
                            int msg;
                            if (entry->key_index == DOOR_RABBIT_KEY_INDEX) {
                                msg = SaveImage::num_glowing_rabbits_found() ? DOOR_MSG_RABBITS_FOUND
                                                                            : DOOR_MSG_RABBITS_MISSING;
                            } else {
                                int idx2 = create_param;
                                int sel = 1;
                                int in_range = (unsigned)idx2 >= DOOR_FIRST_KEY_MODEL
                                        && (unsigned)idx2 <= DOOR_LAST_PLAIN_KEY_MODEL;
                                if (!in_range) {
                                    if (!(g_save_block.file.file_flags & DOOR_ANY_KEY_BITS))
                                        sel = 0;
                                }
                                msg = sel ? entry->msg : DOOR_MSG_NEED_KEY;
                            }
                            if (b->show_message(*this, (short)msg, &m_speed, 0, DOOR_MSG_ARG) != 0) {
                                set_state(&s_talking_to_player_state, (int)b);
                                if (entry->key_index == DOOR_STAR_KEY_INDEX)
                                    g_save_block.file.event_flags |= FILE_EVENT_KEY_DOOR_5_MESSAGE_SHOWN;
                                return 1;
                            }
                        }
                    } else if (b->try_talk_to_key_door() != 0) {
                        set_state(&s_unlocking_with_key_state, (int)b);
                        return 1;
                    }
                }
            }
        }
        try_open_door((m_key_model_idx != 0) ? &s_char_change_state : &s_open_close_state, b);
    }
    return 1;
}

int daDoor_c::is_kuppa_msg_bgm_over()
{
    return *s_kuppa_msg_bgm_countdown == 0 && g_music_volume == (SOUND_VOLUME_MAX << 12) && g_sub_volume == 0;
}

int daDoor_c::fade_out_kuppa_msg_bgm()
{
    int r = daDoor_c::update_kuppa_msg_bgm();
    if (r == 0)
        return 0;
    return Audio::play_sub(NCS_BGM_KUPPAMSG, SOUND_VOLUME_MAX, 0, FX32_CONST(7.1333), 0);
}

int daDoor_c::update_kuppa_msg_bgm()
{
    int r = dec_if_above0_short(s_kuppa_msg_bgm_countdown);
    if (r) {
        Audio::play_sub(NCS_BGM_KUPPAMSG, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
    }
    return s_kuppa_msg_bgm_countdown[0] == 0;
}

void daDoor_c::start_kuppa_msg_bgm(int v)
{
    s_kuppa_msg_bgm_countdown[0] = v;
}

int daDoor_c::update_char_intro(daPly_c* player)
{
    if (create_param != DOOR_LAST_KEY_MODEL) {
        if (m_timer == 0) {
            if ((player)->try_start_character_intro() != 0) {
                Audio::play_sub(NCS_BGM_DEBUT, 0, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
                m_timer = DOOR_DEBUT_FRAMES;
            }
        } else if (dec_if_above0_byte(&m_timer) == 0) {
            Audio::play_sub(NCS_BGM_DEBUT, SOUND_VOLUME_MAX, 0, FX32_CONST(7.1333), 0);
            m_timer += 1;
            return 0;
        }
    } else if (m_timer == 0) {
        m_timer = player->try_exit_white_door_with_star();
    } else {
        return 0;
    }
    return 1;
}

void daDoor_c::place_player(daPly_c* pl, FxVec3* a, FxVec3* b)
{
    FxVec3* v;
    if (m_scale.z > 0) {
        pl->m_angle.y = m_angle.y + DEG(180);
        v = a;
    } else {
        pl->m_angle.y = m_angle.y;
        v = b;
    }
    pl->m_prev_angle.y = pl->m_angle.y;
    vec3_rotate_y_and_translate(&pl->m_pos, &m_pos, m_angle.y, v);
}

int daDoor_c::try_open_door(void* state, daPly_c* player)
{
    if (state == 0) {
        state = &s_open_close_state;
    } else if (player->can_enter_door(m_scale.z <= 0) == 0) {
        return 0;
    }
    static FxVec3 s_enter_pos(0, 0, FX32_CONST(100));
    static FxVec3 s_enter_neg(0, 0, -FX32_CONST(100));
    place_player(player, &s_enter_pos, &s_enter_neg);
    set_state(state, (int)player);
    set_touch_screen_delay();
    return 1;
}

static inline int Abs(int v)
{
    return v < 0 ? -v : v;
}

int daDoor_c::is_in_front_of_player(daPly_c* r1)
{
    int a;
    if (Abs(m_scale.x) <= FX32_CONST(75) && Abs(m_scale.y) <= FX32_CONST(50)
        && Abs(m_scale.z) <= FX32_CONST(110)) {
        if (m_scale.z < 0)
            a = m_angle.y;
        else
            a = m_angle.y + DEG(180);
        a = (short)a;
        if (angle_delta(a, r1->m_angle.y) < DEG(45))
            return 1;
    }
    return 0;
}

daPly_c* daDoor_c::calculate_relative_player_pos()
{
    FxVec3 v;
    daPly_c* player = g_players[g_local_player_id];
    vec3_sub(&v, &player->m_pos, &m_pos);
    vec3_rotate_y_and_translate(&m_scale, &g_zero_vector3, (-m_angle.y), &v);
    return player;
}

int daDoor_c::set_state(void* state, int state_arg)
{
    m_state = state;
    DaDoorStateRecord* record = (DaDoorStateRecord*)m_state;
    if (record->enter == 0)
        return 1;
    return (this->*record->enter)(state_arg);
}

s32 daDoor_c::cleanup_resources()
{
    DoorVariantInfo* e = &g_door_variant_table[create_param];
    dExtSimpleModel_c* key;
    e->file->release();
    g_door_open_animation_file.release();
    key = m_key_model;
    if (key != 0) {
        delete key;
        e->key_file->release();
    }
    if (m_key_file != 0) {
        unsigned int v = create_param;
        if (v >= DOOR_FIRST_KEY_MODEL && v <= DOOR_LAST_KEY_MODEL)
            unload_key_models(v - DOOR_KEY_MODEL_BIAS);
        m_key_file->release();
    }
    return 1;
}

void daDoor_c::on_pending_destroy()
{ }

s32 daDoor_c::render()
{
    if (is_area_showing((char)m_angle.x) != 0 || is_area_showing((char)m_angle.z) != 0) {
        dExtSimpleModel_c* key;
        m_model.render(0);
        key = m_key_model;
        if (key != 0) {
            key->pose_from_root(*m_model.data.transforms);
            m_key_model->render(0);
        }
    }
    return 1;
}

s32 daDoor_c::behavior()
{
    int res = (int)calculate_relative_player_pos();
    DaDoorStateRecord* node = (DaDoorStateRecord*)m_state;
    if (*&node->execute != 0) {
        (this->*(node->execute))(res);
    }
    return 1;
}

inline u32 daDoor_c::get_param1() const
{
    return create_param;
}

s32 daDoor_c::init_resources()
{
    unsigned int idx;
    DoorVariantInfo* e;
    void* f;
    void* an;
    FxVec3 scaled_pos;
    int player_arg;
    int b;
    int x;
    int y;
    int z;

    create_param = get_param1() >> 0x10;

    static FxVec3 s_door_off(FX32_CONST(75), 0, 0);

    vec3_rotate_y_and_translate(&m_pos, &m_pos, m_angle.y, &s_door_off);

    idx = create_param;
    e = &g_door_variant_table[idx];
    f = dExtSimpleModel_c::load_file(*e->file);
    m_model.set_file((BMDFile*)f, 1, 1);

    b = g_game_mode;
    b = b == 0;
    if (b != 0) {
        if (e->stars_needed > 0) {
            m_key_file = &g_power_star_model_file;
        } else if (e->key_index >= 0) {
            unsigned int t = create_param;
            if (t >= DOOR_FIRST_KEY_MODEL && t <= DOOR_LAST_KEY_MODEL) {
                m_key_model_idx = (t - DOOR_KEY_IDX_BIAS);
                load_key_models(m_key_model_idx + 1);
                m_key_file = g_key_model_files[m_key_model_idx + 1];
                if (create_param == DOOR_KEY_MODEL_SKIPPED)
                    m_key_model_idx = 0;
            } else {
                m_key_file = &g_koopa_key_model_file;
            }
        }
        if (m_key_file != 0) {
            dExtSimpleModel_c::load_file(*m_key_file);
        }
    }

    an = dExtFrameCtrl_c::load_file(g_door_open_animation_file);
    m_model.set_anim((BCAFile*)an, ANIM_PLAY_ONCE, FX32_ONE, 0);

    vec3_asr(&scaled_pos, &m_pos, DOOR_POS_SHIFT);
    MatrixStack::trans_s(scaled_pos.x, scaled_pos.y, scaled_pos.z);
    MatrixStack::yrot_m(m_angle.y);
    m_model.mat4x3 = g_scratch_mtx;

    if (e->key_file != 0) {
        m_key_model = new dExtSimpleModel_c;
        f = dExtSimpleModel_c::load_file(*e->key_file);
        m_key_model->set_file((BMDFile*)f, 1, -1);
        m_key_model->mat4x3 = g_scratch_mtx;
    }

    {
        int w;
        y = m_pos.y;
        z = m_pos.z;
        x = m_pos.x;
        w = y + FX32_CONST(180);
        m_speed.x = x;
        m_speed.y = w;
        {
            unsigned char bi = g_local_player_id;
            m_speed.z = z;
            player_arg = (int)g_players[bi];
        }
    }
    calculate_relative_player_pos();

    if (Abs(m_scale.x) <= FX32_CONST(75) && Abs(m_scale.y) <= FX32_CONST(50)
        && Abs(m_scale.z) <= FX32_CONST(500))
        set_state(&s_open_close_near_end_state, player_arg);
    else
        set_state(&s_stay_closed_state, player_arg);
    return 1;
}

daDoor_c* da_door_c_class_init()
{
    return new daDoor_c;
}
