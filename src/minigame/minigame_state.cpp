#include "minigame/minigame_number.h"
#include "game/actor/profile_ids.h"

#define MG_STATE_CENTRE_X        0x80
#define MG_STATE_CENTRE_Y        0x60
#define MG_STATE_SCREEN_HEIGHT   0xc0
#define MG_STATE_FADE_FRAMES     0x1e
#define MG_STATE_SOUND_FADE_FRAMES 0x3c
#define MG_STATE_SCENE_WIPE_TYPE 2
#define MG_STATE_HOLD_1S         60
#define MG_STATE_HOLD_2S         120
#define MG_STATE_HOLD_3S         180
#define MG_STATE_HOLD_5S         300
#define MG_STATE_RESULTS_Y       0x60
#define MG_STATE_NEXT_ROUND_FRAMES 15
#define MG_STATE_RESULT_WAIT     100
#define MG_STATE_RETRY_WAIT_FRAMES 10
#define MG_STATE_HI_SCORE_Y      0x14
#define MG_STATE_COUNT           20
#define MG_STATE_HUNDREDS_DX     4
#define MG_STATE_TENS_DX         0x1c
#define MG_STATE_ONES_DX         0x2c
#define MG_STATE_LABEL_DX        0x24
#define MG_STATE_SUFFIX_DX       0x10
#define MG_STATE_TEXT_LABEL      3
#define MG_STATE_TEXT_SUFFIX     7
#define MG_STATE_TOP_BANNER_Y    0x1c
#define MG_STATE_BLINK_X         0xe0
#define MG_STATE_BLINK_Y         0xa0

#include "minigame/minigame_state.h"
#include "minigame/minigame_scene_base.h"
#include "game/scene/scene_base.h"
#include "minigame/minigame_wipe.h"
#include "engine/render/sprite_attributes.h"
#include "game/player/player_controls.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"

extern "C" {
extern void free_gfx_slots_by_id(int arg);
extern int get_game_language(void);
extern void mg_commit_records(void);
extern int mg_get_submitted_score(void);
extern int mg_is_new_record(void);
extern void mg_restore_music(void);
extern void mg_play_jingle(void* id);
extern void mg_start_music(void);
extern void mg_render_sub_sprite_mtx(OamEntry* a, int b, int c, struct Mat2x2* d);
extern int mg_get_top_screen_y_offset(void);
extern int mg_check_banner_button(int arg);
extern void mg_show_banner(int file, int x, int y, int screen, int priority, short style);
extern void mg_draw_big_number(int x, int y, int num, int screen, int priority, int align, int digit_base);
}
extern void stop_minigame_music_and_sounds(void* c);
extern void mg_set_next_banner(int);

extern void (DMgStateC::*__ptmf_null)();
extern dFdBrightness_c* g_scene_fader;
extern int s_mg_top_screen_y_offset;
extern int s_mg_banner_buttons_armed;
extern int g_mg_coins_show_delta;
extern int s_mg_coins_delta_shown;

int s_mg_score_x = 0x80;
int s_mg_record_banner_x = 0x80;
int s_mg_draw_banner_y = 0x58;
int s_mg_score_digits_x = 0x80;
int s_mg_win_banner_y = 0x60;
int s_mg_results_banner_y = -MG_STATE_RESULTS_Y;
int s_mg_draw_banner_x = 0x80;
int s_mg_quit_x = 0x80;
int s_mg_score_digits_y = 0x80;
int s_mg_retry_banner_y = 0x28;
int s_mg_lose_banner_x = 0x80;
int s_mg_record_banner_y = 0x60;
int s_mg_clear_banner_x = 0x80;
int s_mg_clear_banner_y = 0x60;
int s_mg_results_banner_x = 0x80;
int s_mg_win_banner_x = 0x80;
int s_mg_lose_banner_y = 0x60;
int s_mg_retry_banner_x = 0x80;
int s_mg_play_again_y = 0x6c;
int s_mg_score_y = 0x60;
int s_mg_next_banner = MG_BANNER_NONE;
int s_mg_quit_y = 0x9c;
int s_mg_play_again_x = 0x80;
int s_mg_top_banner_y = 0x60;
int s_mg_top_banner_x = 0x80;
int s_mg_main_banner_y = 0x40;
int s_mg_main_banner_x = 0x80;
extern OamEntry* s_mg_text_sprites_english[];
extern OamEntry* s_mg_text_sprites_spanish[];
extern OamEntry* s_mg_text_sprites_french[];
extern OamEntry* s_mg_text_sprites_german[];
extern OamEntry* s_mg_text_sprites_italian[];
OamEntry** s_mg_state_text_sprites_by_language[] = {
    s_mg_text_sprites_english, s_mg_text_sprites_spanish, s_mg_text_sprites_french,
    s_mg_text_sprites_german,  s_mg_text_sprites_italian,
};

void mg_reset_banner_layout(void)
{
    s_mg_clear_banner_x = MG_STATE_CENTRE_X;
    s_mg_record_banner_x = MG_STATE_CENTRE_X;
    s_mg_clear_banner_y = MG_STATE_CENTRE_Y;
    s_mg_results_banner_x = MG_STATE_CENTRE_X;
    s_mg_main_banner_x = MG_STATE_CENTRE_X;
    s_mg_record_banner_y = MG_STATE_CENTRE_Y;
    s_mg_win_banner_x = MG_STATE_CENTRE_X;
    s_mg_win_banner_y = MG_STATE_CENTRE_Y;
    s_mg_lose_banner_x = MG_STATE_CENTRE_X;
    s_mg_lose_banner_y = MG_STATE_CENTRE_Y;
    s_mg_results_banner_y = -MG_STATE_RESULTS_Y;
    s_mg_main_banner_y = 0x40;
    s_mg_draw_banner_y = 0x58;
    s_mg_retry_banner_y = 0x28;
    s_mg_play_again_y = 0x6c;
    s_mg_quit_y = 0x9c;
    s_mg_next_banner = MG_BANNER_NONE;
    s_mg_banner_buttons_armed = 1;
    s_mg_draw_banner_x = MG_STATE_CENTRE_X;
    s_mg_top_banner_x = MG_STATE_CENTRE_X;
    s_mg_top_banner_y = MG_STATE_CENTRE_Y;
    s_mg_retry_banner_x = MG_STATE_CENTRE_X;
    s_mg_play_again_x = MG_STATE_CENTRE_X;
    s_mg_quit_x = MG_STATE_CENTRE_X;
    s_mg_score_x = MG_STATE_CENTRE_X;
    s_mg_score_y = MG_STATE_CENTRE_Y;
    s_mg_score_digits_x = MG_STATE_CENTRE_X;
    s_mg_score_digits_y = 0x80;
}

DMgStateC::DMgStateC()
    : m_state(-1)
    , m_timer(0)
    , m_unused_value(0)
    , m_suspended(0)
{ }

void DMgStateC::set_state(s32 state)
{
    static Callback s_enter_table[MG_STATE_COUNT] = {
        &DMgStateC::round_clear_enter,
        &DMgStateC::next_round_enter,
        &DMgStateC::round_banner5_enter,
        &DMgStateC::retry_prompt_enter,
        &DMgStateC::win_enter,
        &DMgStateC::lose_enter,
        &DMgStateC::lose_resume_enter,
        &DMgStateC::draw_enter,
        &DMgStateC::tie_enter,
        &DMgStateC::round_clear_top_enter,
        &DMgStateC::retry_prompt_b_enter,
        &DMgStateC::score_then_round_enter,
        &DMgStateC::retry_prompt_wide_enter,
        &DMgStateC::retry_prompt_wide_b_enter,
        &DMgStateC::digits_then_round_enter,
        &DMgStateC::banner_e_then_round_enter,
        &DMgStateC::results_enter,
        &DMgStateC::results_new_record_enter,
        &DMgStateC::game_over_enter,
        &DMgStateC::finished_enter,
    };

    m_state = state;
    m_enter = s_enter_table[m_state];
    m_render = 0;
    if (m_enter)
        (this->*m_enter)();
}

void DMgStateC::behavior()
{
    if (m_state == -1)
        return;
    approach_linear(m_timer, 0, 1);
    if (m_behavior == 0)
        return;
    (this->*m_behavior)();
}

void DMgStateC::render()
{
    if (m_state == -1)
        return;
    if (m_render == 0)
        return;
    (this->*m_render)();
}

void DMgStateC::round_clear_enter()
{
    int prev_id, id;
    m_timer = MG_STATE_HOLD_3S;
    prev_id = s_mg_next_banner;
    id = MG_BANNER_LEVEL_CLEAR;
    if (prev_id != MG_BANNER_NONE) {
        s_mg_next_banner = MG_BANNER_NONE;
        id = prev_id;
    }
    mg_show_banner(id, s_mg_clear_banner_x, s_mg_clear_banner_y, -1, -1, MG_BANNER_STYLE_AUTO);
    mg_play_jingle((void*)NCS_BGM_MINICLEAR);
    m_behavior = &DMgStateC::round_clear_update;
}

void DMgStateC::round_clear_update()
{
    dScMgBase_c* scene = g_mg_scene;
    if (g_scene_fader->is_at_end()) {
        g_scene_fader->set_backward_time(MG_STATE_FADE_FRAMES, 0);
        free_gfx_slots_by_id(MG_BANNER_NONE);
        mg_restore_music();
        mg_start_music();
        scene->call_start_round(m_state);
        m_timer = 0;
        m_state = -1;
        m_unused_value = 0;
        m_suspended = 0;
    } else {
        if (m_timer != 0)
            return;
        if (g_scene_fader->is_between_start_and_end())
            return;
        if (scene == 0)
            return;
        if (scene->can_end_state(m_state) == 0)
            return;
        g_scene_fader->set_forward_time(MG_STATE_FADE_FRAMES, 0);
    }
}

void DMgStateC::next_round_enter()
{
    m_timer = MG_STATE_NEXT_ROUND_FRAMES;
    m_behavior = &DMgStateC::next_round_update;
}

void DMgStateC::next_round_update()
{
    if (g_scene_fader->is_at_end() != 0) {
        dScMgBase_c* scene = g_mg_scene;
        if (scene == 0)
            return;
        if (scene->can_end_state(m_state) == 0)
            return;
        g_scene_fader->set_backward_time(MG_STATE_FADE_FRAMES, 0);
        free_gfx_slots_by_id(MG_BANNER_NONE);
        scene->call_start_round(m_state);
        m_timer = 0;
        m_state = -1;
        m_unused_value = 0;
        m_suspended = 0;
    } else {
        if (m_timer != 0)
            return;
        if (g_scene_fader->is_between_start_and_end() != 0)
            return;
        g_scene_fader->set_forward_time(MG_STATE_FADE_FRAMES, 0);
    }
}

void DMgStateC::round_banner5_enter()
{
    m_timer = MG_STATE_HOLD_3S;
    mg_show_banner(
            MG_BANNER_HI_SCORE, s_mg_record_banner_x, s_mg_record_banner_y, -1, -1, MG_BANNER_STYLE_AUTO
    );
    mg_play_jingle((void*)NCS_BGM_MINIHISCORE);
    m_behavior = &DMgStateC::round_banner5_update;
}

void DMgStateC::round_banner5_update()
{
    if (g_scene_fader->is_at_end()) {
        dScMgBase_c* scene = g_mg_scene;
        if (scene == 0)
            return;
        if (scene->can_end_state(m_state) == 0)
            return;
        g_scene_fader->set_backward_time(MG_STATE_FADE_FRAMES, 0);
        free_gfx_slots_by_id(MG_BANNER_NONE);
        mg_restore_music();
        mg_start_music();
        scene->call_start_round(m_state);
        m_timer = 0;
        m_state = -1;
        m_unused_value = 0;
        m_suspended = 0;
    } else {
        if (m_timer != 0)
            return;
        if (g_scene_fader->is_between_start_and_end() == 0)
            g_scene_fader->set_forward_time(MG_STATE_FADE_FRAMES, 0);
    }
}

void DMgStateC::retry_prompt_enter()
{
    int prev_id, id;
    m_timer = MG_STATE_HOLD_1S;
    prev_id = s_mg_next_banner;
    id = MG_BANNER_GAME_OVER;
    if (prev_id != MG_BANNER_NONE) {
        s_mg_next_banner = MG_BANNER_NONE;
        id = prev_id;
    }
    mg_show_banner(id, s_mg_main_banner_x, s_mg_main_banner_y, -1, -1, MG_BANNER_STYLE_AUTO);
    mg_play_jingle((void*)NCS_BGM_MINIOVER);
    m_behavior = &DMgStateC::retry_prompt_update;
}

void DMgStateC ::retry_prompt_update()
{
    dFdBrightness_c* fader;
    if (mg_check_banner_button(MG_BANNER_RETRY)) {
        fader = g_scene_fader;
        fader->set_forward_time(MG_STATE_FADE_FRAMES, 0);
        m_behavior = &DMgStateC::update_retry_fade_out;
        return;
    }
    if (mg_check_banner_button(MG_BANNER_QUIT) || mg_check_banner_button(MG_BANNER_GIVE_UP)) {
        fader = g_scene_fader;
        if (fader->is_between_start_and_end())
            return;
        dScene_c::set_faders(&g_scene_wipe);
        g_scene_wipe.set_type(MG_STATE_SCENE_WIPE_TYPE);
        dScene_c::start_scene_fade(PROFILE_MINIGAME, 0, 0);
        stop_minigame_music_and_sounds((void*)MG_STATE_SOUND_FADE_FRAMES);
        return;
    }
    if (m_timer != 0)
        return;
    mg_show_banner(MG_BANNER_RETRY, s_mg_play_again_x, s_mg_play_again_y, -1, -1, MG_BANNER_STYLE_AUTO);
    mg_show_banner(MG_BANNER_QUIT, s_mg_quit_x, s_mg_quit_y, -1, -1, MG_BANNER_STYLE_AUTO);
}

void DMgStateC::update_retry_fade_out()
{
    if (g_scene_fader->is_at_end() == 0)
        return;
    dScMgBase_c* scene = g_mg_scene;
    if (scene == 0)
        return;
    g_scene_fader->set_backward_time(MG_STATE_FADE_FRAMES, 0);
    free_gfx_slots_by_id(MG_BANNER_NONE);
    mg_restore_music();
    mg_start_music();
    scene->call_start_round(m_state);
    m_timer = 0;
    m_state = -1;
    m_unused_value = 0;
    m_suspended = 0;
}

void DMgStateC::win_enter()
{
    int prev_id, id;
    m_timer = MG_STATE_HOLD_2S;
    prev_id = s_mg_next_banner;
    id = MG_BANNER_YOU_WIN;
    if (prev_id != MG_BANNER_NONE) {
        s_mg_next_banner = MG_BANNER_NONE;
        id = prev_id;
    }
    mg_show_banner(id, s_mg_win_banner_x, s_mg_win_banner_y, -1, -1, MG_BANNER_STYLE_AUTO);
    Audio::play_bank2_2_d(NCS_SE_MGM_CASINO_WIN);
    m_behavior = &DMgStateC::win_update;
}

void DMgStateC::win_update()
{
    if (m_timer > MG_STATE_RESULT_WAIT)
        return;
    if (m_timer != 0)
        return;
    dScMgBase_c* scene = g_mg_scene;
    if (scene == 0)
        return;
    if (scene->can_end_state(m_state) == 0)
        return;
    free_gfx_slots_by_id(MG_BANNER_NONE);
    mg_restore_music();
    mg_start_music();
    scene->call_start_round(m_state);
    m_timer = 0;
    m_state = -1;
    m_unused_value = 0;
    m_suspended = 0;
}

void DMgStateC::lose_enter()
{
    m_timer = MG_STATE_HOLD_2S;
    mg_show_banner(MG_BANNER_TOO_BAD, s_mg_lose_banner_x, s_mg_lose_banner_y, -1, -1, MG_BANNER_STYLE_AUTO);
    Audio::play_bank2_2_d(NCS_SE_MGM_CASINO_BAD);
    m_behavior = &DMgStateC::lose_update;
}

void DMgStateC::lose_update()
{
    int state = m_timer;
    if (state > MG_STATE_RESULT_WAIT)
        return;
    dScMgBase_c* p = g_mg_scene;
    int a8 = (p != 0) ? p->m_credits : 0;
    if (a8 == 0) {
        if (state != 0)
            return;
        dScMgBase_c* q = g_mg_scene;
        if (q == 0)
            return;
        if (q->can_end_state(m_state) == 0)
            return;
        g_mg_coins_show_delta = 0;
        s_mg_coins_delta_shown = 0;
        mg_restore_music();
        free_gfx_slots_by_id(MG_BANNER_NONE);
        m_timer = MG_STATE_HOLD_3S;
        m_behavior = &DMgStateC::update_game_over_to_menu;
    } else {
        if (state != 0)
            return;
        dScMgBase_c* scene = g_mg_scene;
        if (scene == 0)
            return;
        if (scene->can_end_state(m_state) == 0)
            return;
        free_gfx_slots_by_id(MG_BANNER_NONE);
        mg_restore_music();
        mg_start_music();
        scene->call_start_round(m_state);
        m_timer = 0;
        m_state = -1;
        m_unused_value = 0;
        m_suspended = 0;
    }
}

void DMgStateC::update_game_over_to_menu()
{
    dFdBrightness_c* fader;
    int v = m_timer;
    if (v == MG_STATE_HOLD_3S - 1) {
        mg_show_banner(
                MG_BANNER_GAME_OVER, s_mg_main_banner_x, s_mg_main_banner_y, -1, -1, MG_BANNER_STYLE_AUTO
        );
        mg_play_jingle((void*)NCS_BGM_MINIOVER);
        return;
    }
    if (v != 0)
        return;
    fader = g_scene_fader;
    if (fader->is_between_start_and_end() != 0)
        return;
    dScene_c::set_faders(&g_scene_wipe);
    g_scene_wipe.set_type(MG_STATE_SCENE_WIPE_TYPE);
    dScene_c::start_scene_fade(PROFILE_MINIGAME, 0, 0);
    stop_minigame_music_and_sounds((void*)MG_STATE_SOUND_FADE_FRAMES);
}

void DMgStateC::lose_resume_enter()
{
    m_timer = MG_STATE_HOLD_2S;
    mg_show_banner(MG_BANNER_TOO_BAD, s_mg_lose_banner_x, s_mg_lose_banner_y, -1, -1, MG_BANNER_STYLE_AUTO);
    Audio::play_bank2_2_d(NCS_SE_MGM_CASINO_BAD);
    m_behavior = &DMgStateC::lose_resume_update;
}

void DMgStateC::lose_resume_update()
{
    int v = m_timer;
    if (v > MG_STATE_RESULT_WAIT)
        return;
    if (v != 0)
        return;
    free_gfx_slots_by_id(MG_BANNER_NONE);
    m_behavior = &DMgStateC::update_after_hidden;
    m_suspended = 1;
    g_mg_coins_show_delta = 0;
    s_mg_coins_delta_shown = 0;
}

void DMgStateC::update_after_hidden()
{
    dScMgBase_c* g = g_mg_scene;
    int cond = g ? g->m_credits : 0;
    if (cond == 0) {
        g = g_mg_scene;
        if (!g)
            return;
        if (!g->can_end_state(m_state))
            return;
        mg_restore_music();
        m_timer = MG_STATE_HOLD_3S;
        m_behavior = &DMgStateC::update_game_over_to_menu;
        return;
    }
    g = g_mg_scene;
    if (!g)
        return;
    if (!g->can_end_state(m_state))
        return;
    mg_restore_music();
    mg_start_music();
    g->call_start_round(m_state);
    m_timer = 0;
    m_state = -1;
    m_unused_value = 0;
    m_suspended = 0;
}

void DMgStateC::draw_enter()
{
    m_timer = MG_STATE_HOLD_2S;
    mg_show_banner(MG_BANNER_DRAW, s_mg_draw_banner_x, s_mg_draw_banner_y, -1, -1, MG_BANNER_STYLE_AUTO);
    m_behavior = &DMgStateC::update_wait_then_resume;
}

void DMgStateC::tie_enter()
{
    m_timer = 0;
    m_behavior = &DMgStateC::update_wait_then_resume;
}

void DMgStateC::update_wait_then_resume()
{
    dScMgBase_c* scene;
    if (m_timer != 0)
        return;
    scene = g_mg_scene;
    if (scene == 0)
        return;
    if (scene->can_end_state(m_state) == 0)
        return;
    free_gfx_slots_by_id(MG_BANNER_NONE);
    scene->call_start_round(m_state);
    m_timer = 0;
    m_state = -1;
    m_unused_value = 0;
    m_suspended = 0;
}

void DMgStateC::round_clear_top_enter()
{
    int id;
    m_timer = MG_STATE_HOLD_3S;
    mg_play_jingle((void*)NCS_BGM_MINICLEAR);
    id = MG_BANNER_LEVEL_CLEAR;
    if (s_mg_next_banner != MG_BANNER_NONE) {
        id = s_mg_next_banner;
        s_mg_next_banner = MG_BANNER_NONE;
    }
    mg_show_banner(
            id,
            s_mg_top_banner_x,
            s_mg_top_banner_y - (s_mg_top_screen_y_offset + MG_STATE_SCREEN_HEIGHT),
            -1,
            -1,
            MG_BANNER_STYLE_FALL
    );
    m_behavior = &DMgStateC::round_clear_top_update;
}

void DMgStateC::round_clear_top_update()
{
    if (m_timer != 0)
        return;
    dScMgBase_c* scene = g_mg_scene;
    if (scene == 0)
        return;
    if (scene->can_end_state(m_state) == 0)
        return;
    free_gfx_slots_by_id(MG_BANNER_NONE);
    mg_restore_music();
    mg_start_music();
    scene->call_start_round(m_state);
    m_timer = 0;
    m_state = -1;
    m_unused_value = 0;
    m_suspended = 0;
}

void DMgStateC::retry_prompt_b_enter()
{
    m_timer = MG_STATE_HOLD_3S;
    mg_play_jingle((void*)NCS_BGM_MINIOVER);
    mg_show_banner(
            MG_BANNER_GAME_OVER, s_mg_retry_banner_x, s_mg_retry_banner_y, -1, -1, MG_BANNER_STYLE_DROP
    );
    m_behavior = &DMgStateC::retry_prompt_b_update;
}

void DMgStateC ::retry_prompt_b_update()
{
    dFdBrightness_c* fader;
    if (mg_check_banner_button(MG_BANNER_RETRY)) {
        fader = g_scene_fader;
        fader->set_forward_time(MG_STATE_FADE_FRAMES, 0);
        m_behavior = &DMgStateC::update_retry_fade_out;
        return;
    }
    if (mg_check_banner_button(MG_BANNER_QUIT) || mg_check_banner_button(MG_BANNER_GIVE_UP)) {
        fader = g_scene_fader;
        if (fader->is_between_start_and_end())
            return;
        dScene_c::set_faders(&g_scene_wipe);
        g_scene_wipe.set_type(MG_STATE_SCENE_WIPE_TYPE);
        dScene_c::start_scene_fade(PROFILE_MINIGAME, 0, 0);
        stop_minigame_music_and_sounds((void*)MG_STATE_SOUND_FADE_FRAMES);
        return;
    }
    if (m_timer != 0)
        return;
    mg_show_banner(MG_BANNER_RETRY, s_mg_play_again_x, s_mg_play_again_y, -1, -1, MG_BANNER_STYLE_AUTO);
    mg_show_banner(MG_BANNER_GIVE_UP, s_mg_quit_x, s_mg_quit_y, -1, -1, MG_BANNER_STYLE_AUTO);
}

void DMgStateC::score_then_round_enter()
{
    m_timer = MG_STATE_HOLD_3S;
    mg_play_jingle((void*)NCS_BGM_MINIHISCORE);
    m_behavior = &DMgStateC::score_then_round_update;
    m_render = &DMgStateC::draw_score;
}

void DMgStateC::score_then_round_update()
{
    if (g_scene_fader->is_at_end()) {
        dScMgBase_c* scene = g_mg_scene;
        if (scene == 0)
            return;
        if (scene->can_end_state(m_state) == 0)
            return;
        g_scene_fader->set_backward_time(MG_STATE_FADE_FRAMES, 0);
        free_gfx_slots_by_id(MG_BANNER_NONE);
        mg_restore_music();
        mg_start_music();
        scene->call_start_round(m_state);
        m_timer = 0;
        m_state = -1;
        m_unused_value = 0;
        m_suspended = 0;
    } else {
        if (m_timer != 0)
            return;
        if (g_scene_fader->is_between_start_and_end() == 0)
            g_scene_fader->set_forward_time(MG_STATE_FADE_FRAMES, 0);
    }
}

void DMgStateC::retry_prompt_wide_enter()
{
    retry_prompt_wide_b_enter();
}

void DMgStateC::retry_prompt_wide_b_enter()
{
    m_timer = MG_STATE_RETRY_WAIT_FRAMES;
    m_behavior = &DMgStateC::update_retry_prompt;
}

void DMgStateC::update_retry_prompt()
{
    if (m_timer == 0) {
        if (mg_check_banner_button(MG_BANNER_RETRY) != 0) {
            g_scene_fader->set_forward_time(MG_STATE_FADE_FRAMES, 0);
            m_behavior = &DMgStateC::update_retry_fade_out;
            return;
        }
        if (mg_check_banner_button(MG_BANNER_QUIT) == 0) {
            if (mg_check_banner_button(MG_BANNER_GIVE_UP) == 0)
                return;
        }
        if (g_scene_fader->is_between_start_and_end() != 0)
            return;
        dScene_c::set_faders(&g_scene_wipe);
        g_scene_wipe.set_type(MG_STATE_SCENE_WIPE_TYPE);
        dScene_c::start_scene_fade(PROFILE_MINIGAME, 0, 0);
        stop_minigame_music_and_sounds((void*)MG_STATE_SOUND_FADE_FRAMES);
        return;
    }
    mg_show_banner(MG_BANNER_RETRY, s_mg_play_again_x, s_mg_play_again_y, -1, -1, MG_BANNER_STYLE_AUTO);
    mg_show_banner(MG_BANNER_QUIT, s_mg_quit_x, s_mg_quit_y, -1, -1, MG_BANNER_STYLE_AUTO);
    m_timer = 0;
}

void DMgStateC::digits_then_round_enter()
{
    m_timer = MG_STATE_HOLD_3S;
    mg_show_banner(
            MG_BANNER_HI_SCORE, s_mg_record_banner_x, s_mg_record_banner_y, -1, -1, MG_BANNER_STYLE_AUTO
    );
    mg_play_jingle((void*)NCS_BGM_MINIHISCORE);
    m_behavior = &DMgStateC::update_fade_then_resume;
    m_render = &DMgStateC::draw_score_digits;
}

void DMgStateC::update_fade_then_resume()
{
    if (g_scene_fader->is_at_end()) {
        dScMgBase_c* scene = g_mg_scene;
        if (scene == 0)
            return;
        if (scene->can_end_state(m_state) == 0)
            return;
        g_scene_fader->set_backward_time(MG_STATE_FADE_FRAMES, 0);
        mg_restore_music();
        mg_start_music();
        scene->call_start_round(m_state);
        free_gfx_slots_by_id(MG_BANNER_NONE);
        m_timer = 0;
        m_state = -1;
        m_unused_value = 0;
        m_suspended = 0;
    } else {
        if (m_timer != 0)
            return;
        if (g_scene_fader->is_between_start_and_end() == 0)
            g_scene_fader->set_forward_time(MG_STATE_FADE_FRAMES, 0);
    }
}

void DMgStateC::banner_e_then_round_enter()
{
    m_timer = MG_STATE_HOLD_1S;
    mg_show_banner(MG_BANNER_TIME_OVER, s_mg_main_banner_x, s_mg_main_banner_y, -1, -1, MG_BANNER_STYLE_AUTO);
    mg_play_jingle((void*)NCS_BGM_MINIOVER);
    m_behavior = &DMgStateC::update_fade_then_resume;
}

void DMgStateC::results_enter()
{
    if (mg_is_new_record()) {
        results_new_record_enter();
        return;
    }
    mg_show_banner(
            MG_BANNER_RESULT_HI_SCORE, MG_STATE_CENTRE_X, MG_STATE_HI_SCORE_Y, -1, -1, MG_BANNER_STYLE_AUTO
    );
    m_timer = MG_STATE_HOLD_2S;
    m_behavior = &DMgStateC::results_update;
    m_render = &DMgStateC::draw_record_table;
    mg_commit_records();
}

void DMgStateC::results_update()
{
    int ok;
    if (m_timer != 0)
        return;
    ok = 0;
    if (g_touch_info[g_active_player_slot].held != 0) {
        if (g_touch_info[g_active_player_slot].edge != 0)
            ok = 1;
    }
    if (ok == 0)
        return;
    sound_play_bank2_2_d(NCS_SE_SYS_TITLE_BUTTON);
    free_gfx_slots_by_id(MG_BANNER_RESULT_HI_SCORE);
    m_render = __ptmf_null;
    retry_prompt_wide_enter();
}

void DMgStateC::results_new_record_enter()
{
    mg_show_banner(
            MG_BANNER_RESULT_HI_SCORE, MG_STATE_CENTRE_X, MG_STATE_HI_SCORE_Y, -1, -1, MG_BANNER_STYLE_AUTO
    );
    m_timer = MG_STATE_HOLD_5S;
    m_behavior = &DMgStateC::results_new_record_update;
    m_render = &DMgStateC::draw_record_table;
    mg_commit_records();
}

void DMgStateC::results_new_record_update()
{
    int idx;
    int flag;
    dScMgBase_c* scene;
    int v;
    int s;
    int id;

    if (m_timer == 0) {
        idx = g_active_player_slot;
        flag = 0;
        if (g_touch_info[idx].held != 0) {
            if (g_touch_info[idx].edge != 0)
                flag = 1;
        }
        if (flag != 0) {
            free_gfx_slots_by_id(MG_BANNER_RESULT_HI_SCORE);
            sound_play_bank2_2_d(NCS_SE_SYS_TITLE_BUTTON);
            m_render = __ptmf_null;
            retry_prompt_wide_enter();
        }
    }

    if (m_timer != MG_STATE_HOLD_3S)
        return;

    scene = g_mg_scene;
    if (scene) {
        scene->on_new_record();
    }

    id = MG_BANNER_HI_SCORE;
    v = s_mg_next_banner;
    if (v != MG_BANNER_NONE) {
        s_mg_next_banner = MG_BANNER_NONE;
        id = v;
    }

    s = s_mg_results_banner_y;
    if (s < 0)
        s -= mg_get_top_screen_y_offset();

    mg_show_banner(id, s_mg_results_banner_x, s, -1, -1, MG_BANNER_STYLE_AUTO);
    mg_play_jingle((void*)NCS_BGM_MINIHISCORE);
}

void DMgStateC::game_over_enter()
{
    m_timer = MG_STATE_HOLD_3S;
    mg_show_banner(MG_BANNER_GAME_OVER, s_mg_main_banner_x, s_mg_main_banner_y, -1, -1, MG_BANNER_STYLE_AUTO);
    mg_play_jingle((void*)NCS_BGM_MINIOVER);
    m_behavior = &DMgStateC::game_over_update;
}

void DMgStateC::game_over_update()
{
    int x = m_timer;
    dScMgBase_c* g = g_mg_scene;
    if (x != 0) {
        int ok = 0;
        if (g_touch_info[g_active_player_slot].held) {
            if (g_touch_info[g_active_player_slot].edge)
                ok = 1;
        }
        if (ok == 0)
            return;
    }
    if (g->can_end_state(m_state) == 0)
        return;
    m_render = __ptmf_null;
    free_gfx_slots_by_id(MG_BANNER_NONE);
    if (mg_is_new_record() != 0) {
        results_new_record_enter();
        return;
    }
    results_enter();
}

void DMgStateC::finished_enter()
{
    int prev_id, id;
    m_timer = MG_STATE_HOLD_3S;
    prev_id = s_mg_next_banner;
    id = MG_BANNER_LEVEL_CLEAR;
    if (prev_id != MG_BANNER_NONE) {
        s_mg_next_banner = MG_BANNER_NONE;
        id = prev_id;
    }
    mg_show_banner(id, s_mg_clear_banner_x, s_mg_clear_banner_y, -1, -1, MG_BANNER_STYLE_AUTO);
    mg_play_jingle((void*)NCS_BGM_MINICLEAR);
    m_behavior = &DMgStateC::finished_update;
}

void DMgStateC::finished_update()
{
    int x = m_timer;
    dScMgBase_c* g = g_mg_scene;
    if (x != 0) {
        int ok = 0;
        if (g_touch_info[g_active_player_slot].held) {
            if (g_touch_info[g_active_player_slot].edge)
                ok = 1;
        }
        if (ok == 0)
            return;
    }
    if (g->can_end_state(m_state) == 0)
        return;
    m_render = __ptmf_null;
    free_gfx_slots_by_id(MG_BANNER_NONE);
    if (mg_is_new_record() != 0) {
        results_new_record_enter();
        return;
    }
    results_enter();
}

void DMgStateC::draw_score()
{
    int r;
    if (g_mg_scene == 0)
        return;
    r = mg_get_submitted_score();
    mg_draw_big_number(s_mg_score_x, s_mg_score_y, r, -1, -1, 0, 0);
}

void DMgStateC::draw_score_digits()
{
    unsigned int r;
    int idx;

    if (g_mg_scene == 0)
        return;

    r = mg_get_submitted_score();
    mg_draw_big_number(
            s_mg_score_digits_x + MG_STATE_HUNDREDS_DX, s_mg_score_digits_y, r / 100, -1, -1, MG_BIGNUM_END, 0
    );

    r = mg_get_submitted_score();
    mg_draw_big_number(
            s_mg_score_digits_x + MG_STATE_TENS_DX,
            s_mg_score_digits_y,
            r % 100 / 10,
            -1,
            -1,
            MG_BIGNUM_END,
            0
    );

    r = mg_get_submitted_score();
    mg_draw_big_number(
            s_mg_score_digits_x + MG_STATE_ONES_DX, s_mg_score_digits_y, r % 10, -1, -1, MG_BIGNUM_END, 0
    );

    idx = get_game_language();
    mg_render_sub_sprite_mtx(
            s_mg_state_text_sprites_by_language[idx][MG_STATE_TEXT_LABEL],
            s_mg_score_digits_x - MG_STATE_LABEL_DX,
            s_mg_score_digits_y,
            0
    );

    idx = get_game_language();
    mg_render_sub_sprite_mtx(
            s_mg_state_text_sprites_by_language[idx][MG_STATE_TEXT_SUFFIX],
            s_mg_score_digits_x + MG_STATE_SUFFIX_DX,
            s_mg_score_digits_y,
            0
    );
}

void DMgStateC::draw_record_table()
{
    dScMgBase_c* scene = g_mg_scene;
    if (scene == 0)
        return;
    scene->draw_record_table();
    if (m_timer > 0)
        return;
    scene->draw_blink_sprite(MG_STATE_BLINK_X, MG_STATE_BLINK_Y);
}

void mg_place_banners_on_top_screen(void)
{
    int v1 = -MG_STATE_TOP_BANNER_Y - mg_get_top_screen_y_offset();
    s_mg_win_banner_x = MG_STATE_CENTRE_X;
    s_mg_win_banner_y = v1;
    {
        int v2 = -MG_STATE_TOP_BANNER_Y - mg_get_top_screen_y_offset();
        s_mg_lose_banner_x = MG_STATE_CENTRE_X;
        s_mg_lose_banner_y = v2;
    }
    {
        int v3 = -MG_STATE_TOP_BANNER_Y - mg_get_top_screen_y_offset();
        s_mg_draw_banner_x = MG_STATE_CENTRE_X;
        s_mg_draw_banner_y = v3;
        s_mg_results_banner_x = MG_STATE_CENTRE_X;
        s_mg_results_banner_y = -MG_STATE_TOP_BANNER_Y;
        s_mg_main_banner_x = MG_STATE_CENTRE_X;
        s_mg_main_banner_y = MG_STATE_CENTRE_Y;
    }
}

void mg_reset_record_banner_pos(void)
{
    s_mg_results_banner_x = MG_STATE_CENTRE_X;
    s_mg_results_banner_y = -MG_STATE_TOP_BANNER_Y;
}

void mg_set_perfect_banner(void)
{
    mg_set_next_banner(MG_BANNER_PERFECT);
}

void mg_set_next_banner(int v)
{
    s_mg_next_banner = v;
}
